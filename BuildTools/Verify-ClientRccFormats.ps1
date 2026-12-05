[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$RuntimeRoot,
    [Parameter(Mandatory=$true)][string]$PackedRoot,
    [string]$SourceRoot=(Split-Path -Parent $PSScriptRoot),
    [switch]$BuildOnly,
    [ValidateRange(30,1800)][int]$TimeoutSeconds=900,
    [string]$GatePath
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
$root=[IO.Path]::GetFullPath($SourceRoot)
$runtime=[IO.Path]::GetFullPath($RuntimeRoot)
$packed=[IO.Path]::GetFullPath($PackedRoot)
if(-not(Test-Path -LiteralPath $runtime -PathType Container)){throw 'RuntimeRoot does not exist.'}
$build=Join-Path $root '_Build\x64\ClientRccFormats'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$run=Join-Path $build ([Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $run | Out-Null
$empty=Join-Path $run 'empty-loose-root'
foreach($relative in @('data\glogic','data\glogic\quest','data\glogic\level','data\glogic\npctalk','data\glogic\genitem','data\animation','data\effect','data\skinobject','data\map')){New-Item -ItemType Directory -Path (Join-Path $empty $relative) -Force | Out-Null}
function Write-List([string]$Subfolder,[string]$Filter,[string]$Name){
    $files=@(Get-ChildItem -LiteralPath (Join-Path $runtime $Subfolder) -File -Filter $Filter | Sort-Object Name)
    if(-not $files.Count){throw "Empty native parser input set: $Subfolder"}
    if($files | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }){throw 'Reparse parser inputs are not accepted.'}
    if($files.Name -match '[^\x20-\x7e]'){throw 'Native MBCS test list contains a non-ASCII filename; review the name encoding explicitly.'}
    [IO.File]::WriteAllLines((Join-Path $run $Name),[string[]]$files.Name,[Text.UTF8Encoding]::new($false))
}
Write-List 'data\glogic\npctalk' '*.ntk' 'npc-files.txt'
Write-List 'data\glogic\genitem' '*.genitem' 'genitem-files.txt'
Write-List 'data\glogic\level' '*.lev' 'level-files.txt'
$ids=@()
foreach($file in @((Join-Path $PSScriptRoot 'LiveSystems\uiautobot_live.xml'),(Join-Path $root '=Document\GUI\uiitemshop_live.xml'),(Join-Path $root '=Document\GUI\uilivesystems.xml'))){
    [xml]$xml=Get-Content -LiteralPath $file -Raw
    $ids+=@($xml.INTERFACE.CONTROL|ForEach-Object{[string]$_.Id})
}
$ids=@($ids|Sort-Object -Unique)
if($ids.Count -ne 110){throw 'Expected exactly 110 source-declared feature GUI IDs.'}
[IO.File]::WriteAllLines((Join-Path $run 'gui-feature-ids.txt'),[string[]]$ids,[Text.UTF8Encoding]::new($false))
$sdk=[IO.Path]::GetFullPath((Join-Path $root '..\RanSDK'))
$includes=@("$root\_Include\VS2026",'$(WindowsSDK_IncludePath)',"$root\_Build\x64\Release\Lib_Import","$root\Lib_Client","$root\Lib_Client\G-Logic","$root\Lib_ClientUI","$root\_Include","$sdk\BugTrap","$sdk\DirectX\Include","$sdk\ZLib\Source","$sdk\OggVorbis\Include","$sdk\LZO\lzo\include","$sdk\LZO\lzo","$sdk\Boost","$sdk\LuaPlus\Source","$sdk\LuaPlus\Source\src","$sdk\libcpuid\libcpuid","$sdk\CV\Include\C","$sdk\ETC\Include","$sdk\Freetype\Include") -join ';'
$libs=@('Lib_Network','Lib_Client','Lib_ClientUI','Lib_Engine','Lib_Helper')|ForEach-Object{Join-Path $root "_Build\x64\Release\$_\$_.lib"}
foreach($lib in $libs){if(-not(Test-Path -LiteralPath $lib -PathType Leaf)){throw "Build Release x64 prerequisites first: $lib"}}
$deps=($libs -join ';')+';bcrypt.lib'
$project=Join-Path $build 'VerifyClientRccFormats.vcxproj'
$projectXml=@"
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
<ItemGroup Label="ProjectConfigurations"><ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
<PropertyGroup Label="Configuration"><ConfigurationType>Application</ConfigurationType><PlatformToolset>v145</PlatformToolset><WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion><UseOfMfc>Static</UseOfMfc><CharacterSet>MultiByte</CharacterSet></PropertyGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" /><Import Project="$root\_Props\vs2026_x64.props" />
<PropertyGroup><OutDir>$build\</OutDir><IntDir>$build\obj\</IntDir><TargetName>VerifyClientRccFormats</TargetName></PropertyGroup>
<ItemDefinitionGroup><ClCompile><AdditionalIncludeDirectories>$includes;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories><PreprocessorDefinitions>WIN32;NDEBUG;_MBCS;KR_PARAM;BUILD_BASE;%(PreprocessorDefinitions)</PreprocessorDefinitions><RuntimeLibrary>MultiThreaded</RuntimeLibrary><ExceptionHandling>Sync</ExceptionHandling><FunctionLevelLinking>true</FunctionLevelLinking><PrecompiledHeader>NotUsing</PrecompiledHeader></ClCompile><Link><AdditionalDependencies>$deps;%(AdditionalDependencies)</AdditionalDependencies><SubSystem>Console</SubSystem><OptimizeReferences>true</OptimizeReferences></Link></ItemDefinitionGroup>
<ItemGroup><ClCompile Include="$PSScriptRoot\Verify-ClientRccFormats.cpp"/><ClCompile Include="$PSScriptRoot\Verify-ClientRccEngineConsumers.cpp"/></ItemGroup>
<Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" /></Project>
"@
[IO.File]::WriteAllText($project,$projectXml,[Text.UTF8Encoding]::new($false))
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild=@(& $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\Current\Bin\amd64\MSBuild.exe')|Select-Object -First 1
if(-not $msbuild){throw 'Visual Studio x64 MSBuild was not found.'}
& $msbuild $project /nologo /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$root\" /p:BuildProjectReferences=false /p:CL_MPCount=2 /m:1 /v:minimal *> (Join-Path $build 'build.log')
if($LASTEXITCODE){Get-Content -LiteralPath (Join-Path $build 'build.log') -Tail 50;exit $LASTEXITCODE}
foreach($name in @('BugTrap.dll','D3DCompiler_43.dll','D3DX9_43.dll','VirtualizerSDK64.dll')){Copy-Item -LiteralPath (Join-Path $root "_Bin\x64\Release\$name") -Destination (Join-Path $build $name) -Force}
if($BuildOnly){Write-Output ('PASS: native fixture built; prepared read-only input lists at '+$run);return}
if(-not(Test-Path -LiteralPath $packed -PathType Container)){throw 'Staged PackedRoot does not exist.'}
$exe=Join-Path $build 'VerifyClientRccFormats.exe'
foreach($mode in @('loose','packed')){
    # Fresh processes prevent singleton and static ZIP-index caches from making
    # a packed test pass on previously loaded loose data.
    $arguments=@($runtime,$packed,$mode,$run,$empty)|ForEach-Object{'"'+$_+'"'}
    $process=Start-Process -FilePath $exe -ArgumentList $arguments -WorkingDirectory $run -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $run ($mode+'.log')) -RedirectStandardError (Join-Path $run ($mode+'.stderr.log'))
    $timer=[Diagnostics.Stopwatch]::StartNew()
    while(-not $process.WaitForExit(1000)){
        if($timer.Elapsed.TotalSeconds -gt $TimeoutSeconds){$process.Kill();$process.WaitForExit();throw "Owned native fixture timed out in $mode mode; report directory: $run"}
    }
    $process.Refresh()
    if($process.ExitCode){Get-Content -LiteralPath (Join-Path $run ($mode+'.stderr.log')) -Tail 30;throw "Native $mode parser run failed; report directory: $run"}
}
$loose=Get-Content -LiteralPath (Join-Path $run 'native-loose.json') -Raw|ConvertFrom-Json
$pack=Get-Content -LiteralPath (Join-Path $run 'native-packed.json') -Raw|ConvertFrom-Json
$fields=@('items','itemMetadataSHA256','skills','assassin','skillMetadataSHA256','maps','autoPilotMaps','mapMetadataSHA256','questIndexEntries','questBodies','questMissing','questMetadataSHA256','starters','starterMetadataSHA256','npcFiles','npcDialogs','npcMetadataSHA256','genitems','genitemStructured','genitemNativeParsed','genitemInvalid','genitemOpaque','genitemMetadataSHA256','levels','activeLevelHeaders','opaqueInactiveLevels','nestedActiveWorldRefs','levelMetadataSHA256','guiFeatureControls','guiMetadataSHA256','engineOK')
$differences=@($fields|Where-Object{$loose.$_ -cne $pack.$_})
$engineSame=($loose.engine.comparison|ConvertTo-Json -Depth 20 -Compress) -ceq ($pack.engine.comparison|ConvertTo-Json -Depth 20 -Compress)
if(-not $engineSame){$differences+='engine.comparison'}
$result=[ordered]@{Status=if($differences.Count){'FAIL'}else{'PASS'};ReadOnlyRuntime=$true;FreshProcessPerMode=$true;PackedLooseFallbackDisabled=$true;GuiRoute='explicit-loose-XML';Differences=$differences;NativeLoose='native-loose.json';NativePacked='native-packed.json';ReportDirectory=$run}
[IO.File]::WriteAllText((Join-Path $run 'comparison.json'),($result|ConvertTo-Json -Depth 10),[Text.UTF8Encoding]::new($false))
if($differences.Count){throw ('Native packed/loose semantic mismatch: '+($differences -join ', '))}
if($GatePath){
    $issues=@('GUI definitions use their native loose XML route; RCC coverage is claimed only for ZIP-capable consumers.','EGP and non-CHF skin bytes are checked through native serial adapters; GPU rendering is outside this CPU-only fixture.')
    if($loose.genitemOpaque){$issues+=([string]$loose.genitemOpaque+' original genitem files have no recognized generation tokens.')}
    if($loose.genitemInvalid){$issues+=([string]$loose.genitemInvalid+' original genitems exceed native ITEMSPEC bounds; diagnostic lists and token hashes are preserved, not claimed as successful semantic parses.')}
    if($loose.opaqueInactiveLevels){$issues+=([string]$loose.opaqueInactiveLevels+' inactive legacy LEVs have unsupported decoded headers; current maps references are checked strictly.')}
    if($loose.questMissing){$issues+=([string]$loose.questMissing+' original quest index references fail native body loading; the seven starter quest bodies are mandatory and passed.')}
    if($loose.engine.comparison.effectChar.baselineUnsupportedArrayFiles){$issues+=([string]$loose.engine.comparison.effectChar.baselineUnsupportedArrayFiles+' original grade effect arrays fail safe array bounds checks; exact source SHA allowlists and complete native logical-stream SHA/length equality are tested, semantic parsing and rendering are not claimed.')}
    $gate=[ordered]@{result='PASS';stageRoot=$packed;noLooseFallback=$true;summary=$result;nativeLoose=$loose;nativePacked=$pack;knownOriginalDataIssues=$issues}
    [IO.File]::WriteAllText($GatePath,($gate|ConvertTo-Json -Depth 25),[Text.UTF8Encoding]::new($false))
}
Write-Output ('PASS: true native RCC/loose parser parity; '+$run)
