param([string]$PackageRoot = 'D:\Juver2010\Packages\Juver2026-x64')
$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$binaryRoot = Join-Path $sourceRoot '_Bin\x64\Release'
$runtimeRoot = Join-Path (Split-Path -Parent $sourceRoot) 'jv2026'
$parameterCodec = Join-Path $sourceRoot '_Build\x64\ActualFormatInterop\RuntimeParamInterop.exe'
# This entry point also packages only the migrated master, never local dev CFGs.
foreach ($name in @('param.ini','option.ini','cVer.bin')) {
    $inputFile = Get-Item -LiteralPath (Join-Path $runtimeRoot $name)
    if ($inputFile.PSIsContainer -or ($inputFile.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Master input must be a regular file: $name" }
    if ($name -ne 'cVer.bin') {
        $stream = [IO.File]::OpenRead($inputFile.FullName)
        try {
            $header = New-Object byte[] 4
            if ($stream.Read($header,0,4) -ne 4 -or [BitConverter]::ToUInt32($header,0) -ne 11) { throw 'Package only after master param.ini and option.ini have been migrated to key version 11.' }
        } finally { $stream.Dispose() }
    }
}
if (!(Test-Path -LiteralPath $parameterCodec -PathType Leaf)) { throw 'Build the current RuntimeParamInterop.exe before packaging.' }
$packageDirectory = [IO.Path]::GetFullPath($PackageRoot).TrimEnd('\')
if ((Split-Path -Leaf $packageDirectory) -ne 'Juver2026-x64') { throw 'Unexpected package directory.' }
New-Item -ItemType Directory -Path $packageDirectory -Force | Out-Null
if ((Get-Item -LiteralPath $packageDirectory).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'The package directory must not be a link.' }
$runtimeDlls = @('BugTrap.dll','D3DX9_43.dll','D3DCompiler_43.dll','VirtualizerSDK64.dll')
$roles = @{
    Client = @('GameClient.exe') + $runtimeDlls
    Server = @('ServerSession.exe','ServerLogin.exe','ServerAgent.exe','ServerField.exe','GameClient.exe') + $runtimeDlls
}
foreach ($role in $roles.Keys) {
    $directory = Join-Path $packageDirectory $role
    New-Item -ItemType Directory -Path $directory -Force | Out-Null
    foreach ($name in $roles[$role]) {
        Copy-Item -LiteralPath (Join-Path $binaryRoot $name) -Destination (Join-Path $directory $name) -Force
    }
    # Agent/Field share the same migrated parameters and may checksum the client.
    foreach ($name in @('param.ini','option.ini','cVer.bin')) {
        Copy-Item -LiteralPath (Join-Path $runtimeRoot $name) -Destination (Join-Path $directory $name) -Force
    }
}
$clientTools = Join-Path $packageDirectory 'Client\Tools'
[void](New-Item -ItemType Directory -Path $clientTools -Force)
Copy-Item -LiteralPath $parameterCodec -Destination (Join-Path $clientTools 'RuntimeParamCodec.exe') -Force
$repairRoot = Join-Path $packageDirectory 'Tools\RuntimeRepairs'
[void](New-Item -ItemType Directory -Path $repairRoot -Force)
Copy-Item -LiteralPath $parameterCodec -Destination (Join-Path $repairRoot 'RuntimeParamCodec.exe') -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Repair-TyrannyConfig.ps1') -Destination $repairRoot -Force
$licenseDirectory = Join-Path $packageDirectory 'Licenses'
New-Item -ItemType Directory -Path $licenseDirectory -Force | Out-Null
$sdkRoot = Join-Path (Split-Path -Parent $sourceRoot) 'RanSDK'
foreach ($license in @(
    @('DirectX\Packages\Microsoft.DXSDK.D3DX.9.29.952.8\LICENSE.txt','DirectX-D3DX.txt'),
    @('CV\Lib\LICENSE.TXT','VirtualizerSDK.txt'),
    @('Freetype\docs\LICENSE.TXT','FreeType.txt')
)) {
    $path = Join-Path $sdkRoot $license[0]
    if (Test-Path -LiteralPath $path) { Copy-Item -LiteralPath $path -Destination (Join-Path $licenseDirectory $license[1]) -Force }
}
$forbidden = @('dev-credentials.json','.launch-argument.txt','setup-state.json','localdev-manifest.json','devservers-processes.json')
$files = @(Get-ChildItem -LiteralPath $packageDirectory -File -Recurse)
if (@(Get-ChildItem -LiteralPath $packageDirectory -Recurse -Directory -Force | Where-Object {$_.Name -in @('OperatorBackups','_Private')}).Count) { throw 'Operator backups and private keys must not be packaged.' }
foreach ($file in $files) {
    if ($file.Name -in $forbidden -or $file.Name -match '\.private(?:\.|$)|\.generated\.h$' -or $file.Extension -in @('.scfg','.pdb','.obj','.ilk','.exp','.lib')) {
        throw "A host-specific, private or non-runtime file must not be packaged: $($file.Name)"
    }
    if ($file.Extension -in @('.exe','.dll')) {
        $bytes = [IO.File]::ReadAllBytes($file.FullName)
        if ($bytes.Length -lt 64 -or $bytes[0] -ne 0x4d -or $bytes[1] -ne 0x5a) { throw "Invalid PE file: $($file.Name)" }
        $pe = [BitConverter]::ToInt32($bytes,0x3c)
        if ($pe -lt 0 -or $pe + 6 -ge $bytes.Length -or [BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x8664) {
            throw "Non-AMD64 binary found: $($file.Name)"
        }
    }
}
$manifest = foreach ($file in ($files | Where-Object {$_.Name -notin @('SHA256SUMS.txt','package-manifest.json')} | Sort-Object FullName)) {
    [pscustomobject]@{
        File = $file.FullName.Substring($packageDirectory.Length + 1).Replace('\','/')
        Bytes = $file.Length
        Sha256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
    }
}
[IO.File]::WriteAllText((Join-Path $packageDirectory 'package-manifest.json'),($manifest | ConvertTo-Json -Depth 4),[Text.UTF8Encoding]::new($false))
$checksums = ($manifest | ForEach-Object { "$($_.Sha256)  $($_.File)" }) -join "`r`n"
[IO.File]::WriteAllText((Join-Path $packageDirectory 'SHA256SUMS.txt'),$checksums + "`r`n",[Text.UTF8Encoding]::new($false))
Write-Output "Prepared Client/Server AMD64 package: $packageDirectory"
foreach ($role in @('Client','Server')) {
    $roleRoot = Join-Path $packageDirectory $role
    $roleFiles = Get-ChildItem -LiteralPath $roleRoot -File -Recurse | Where-Object {$_.Name -notin @('SHA256SUMS.txt','package-manifest.json')}
    $roleManifest = foreach ($file in ($roleFiles | Sort-Object FullName)) {
        [pscustomobject]@{
            File = $file.FullName.Substring($roleRoot.Length + 1).Replace([char]0x5c,[char]0x2f)
            Bytes = $file.Length
            Sha256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
        }
    }
    [IO.File]::WriteAllText((Join-Path $roleRoot 'package-manifest.json'),($roleManifest | ConvertTo-Json -Depth 4),[Text.UTF8Encoding]::new($false))
    $roleChecksums = ($roleManifest | ForEach-Object { "$($_.Sha256)  $($_.File)" }) -join "`r`n"
    [IO.File]::WriteAllText((Join-Path $roleRoot 'SHA256SUMS.txt'),$roleChecksums + "`r`n",[Text.UTF8Encoding]::new($false))
}
