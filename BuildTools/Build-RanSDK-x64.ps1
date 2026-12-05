param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release',
    [string[]]$Libraries = @('zlibstatic', 'libogg_static', 'libvorbis_static', 'libvorbisfile_static', 'lzolib', 'luaplus', 'libcpuid', 'freetype', 'BugTrap', 'cryptlib')
)
$ErrorActionPreference = 'Stop'
$sdkRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\RanSDK'))
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
if (!$vs) { throw 'Visual Studio 2026 with C++ tools is required.' }
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$projectMap = [ordered]@{
    zlibstatic = 'ZLib\Source\zlibstatic.vcxproj'
    libogg_static = 'OggVorbis\Source\libogg_static.vcxproj'
    libvorbis_static = 'OggVorbis\Source\libvorbis_static.vcxproj'
    libvorbisfile_static = 'OggVorbis\Source\libvorbisfile_static.vcxproj'
    lzolib = 'LZO\lzo\lzolib.vcxproj'
    luaplus = 'LuaPlus\Source\luaplus.vcxproj'
    libcpuid = 'libcpuid\libcpuid\libcpuid.vcxproj'
    freetype = 'Freetype\builds\win32\vc\freetype.vcxproj'
    BugTrap = 'BugTrap\BugTrap\BugTrap.vcxproj'
    cryptlib = 'CryptoPP\CryptoPP\cryptlib.vcxproj'
}
$logRoot = Join-Path $sdkRoot "_Build\x64\$Configuration\Logs"
New-Item -ItemType Directory -Path $logRoot -Force | Out-Null
$encoding = [Text.UTF8Encoding]::new($false)
$ns = 'http://schemas.microsoft.com/developer/msbuild/2003'
$failed = @()
foreach ($name in $Libraries) {
    if (!$projectMap.Contains($name)) { throw "Unknown SDK library: $name" }
    $original = Join-Path $sdkRoot $projectMap[$name]
    $generated = $original.Replace('.vcxproj', '.x64.vcxproj')
    $text = [IO.File]::ReadAllText($original).Replace('|Win32', '|x64').Replace('<Platform>Win32</Platform>', '<Platform>x64</Platform>').Replace('/MACHINE:X86', '/MACHINE:X64').Replace('<TargetMachine>MachineX86</TargetMachine>', '<TargetMachine>MachineX64</TargetMachine>').Replace('<DebugInformationFormat>EditAndContinue</DebugInformationFormat>', '<DebugInformationFormat>ProgramDatabase</DebugInformationFormat>')
    foreach($sdkProject in $projectMap.Values) {
        $fileName = [IO.Path]::GetFileName($sdkProject)
        $text = $text.Replace($fileName, $fileName.Replace('.vcxproj','.x64.vcxproj'))
    }
    if($name -eq 'lzolib') {
        # The portable C implementations are already included; do not combine
        # them with the legacy i386-only hand-written assembly objects.
        $text = [regex]::Replace($text,'<AdditionalDependencies>.*?</AdditionalDependencies>','<AdditionalDependencies>%(AdditionalDependencies)</AdditionalDependencies>')
        $text = $text.Replace('DLZO_USE_ASM;', '')
    }
    $doc = [Xml.XmlDocument]::new()
    $doc.PreserveWhitespace = $true
    $doc.LoadXml($text)
    foreach ($group in $doc.SelectNodes('/*/*[local-name()="PropertyGroup" and @Label="Configuration"]')) {
        foreach ($pair in @(@('PlatformToolset','v145'), @('WindowsTargetPlatformVersion','10.0'))) {
            $node = $group.SelectSingleNode('*[local-name()="' + $pair[0] + '"]')
            if (!$node) { $node = $doc.CreateElement($pair[0],$ns); [void]$group.AppendChild($node) }
            $node.InnerText = $pair[1]
        }
    }
    $props = $doc.CreateElement('PropertyGroup',$ns)
    $settings = [ordered]@{
        TargetName = $name
        OutDir = "$sdkRoot\_Lib\x64\`$(Configuration)\"
        IntDir = "$sdkRoot\_Build\x64\`$(Configuration)\$name\"
    }
    foreach ($key in $settings.Keys) { $node = $doc.CreateElement($key,$ns); $node.InnerText = $settings[$key]; [void]$props.AppendChild($node) }
    $targetImport = $doc.SelectSingleNode('/*/*[local-name()="Import" and contains(@Project,"Microsoft.Cpp.targets")]')
    [void]$targetImport.ParentNode.InsertBefore($props,$targetImport)
    if ($name -eq 'libcpuid') {
        $assembly = $doc.CreateElement('ItemGroup',$ns)
        $masm = $doc.CreateElement('MASM',$ns)
        $masm.SetAttribute('Include','masm-x64.asm')
        [void]$assembly.AppendChild($masm)
        [void]$targetImport.ParentNode.InsertBefore($assembly,$targetImport)
        foreach ($part in @('props','targets')) {
            $import = $doc.CreateElement('Import',$ns)
            $import.SetAttribute('Project',"`$(VCTargetsPath)\BuildCustomizations\masm.$part")
            if($part -eq 'props') { [void]$targetImport.ParentNode.InsertBefore($import,$targetImport) } else { [void]$targetImport.ParentNode.InsertAfter($import,$targetImport) }
        }
    }
    $writerSettings = [Xml.XmlWriterSettings]::new(); $writerSettings.Encoding = $encoding; $writerSettings.Indent = $false
    $writer = [Xml.XmlWriter]::Create($generated,$writerSettings)
    try { $doc.Save($writer) } finally { $writer.Dispose() }
    $log = Join-Path $logRoot "$name.log"
    & $msbuild $generated /t:Build "/p:Configuration=$Configuration" /p:Platform=x64 "/p:SolutionDir=$sdkRoot\" /m:2 /nologo /v:quiet /fl "/flp:logfile=$log;verbosity=normal" /clp:ErrorsOnly
    if($LASTEXITCODE -ne 0) { $failed += $name }
}
if($failed.Count) { Write-Output ('Failed: ' + ($failed -join ', ')); exit 1 }
Write-Output "SDK x64 libraries built in $sdkRoot\_Lib\x64\$Configuration"
