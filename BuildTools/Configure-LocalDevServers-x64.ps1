param([string]$RuntimeDirectory = 'D:\Juver2010\jv2026-x64')
$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path -Parent $PSScriptRoot
$runtime = [IO.Path]::GetFullPath($RuntimeDirectory).TrimEnd('\')
if (![string]::Equals($runtime, 'D:\Juver2010\jv2026-x64', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Only the isolated jv2026-x64 runtime is supported; original runtime files must stay untouched.'
}
$runtimeItem = Get-Item -LiteralPath $runtime
if (!$runtimeItem.PSIsContainer -or ($runtimeItem.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
    throw 'The isolated runtime must be an existing ordinary directory.'
}
$roles = @(
    @{Name='ServerSession'; Service=32001; Control=32101; Type=2},
    @{Name='ServerLogin'; Service=32002; Control=32102; Type=1},
    @{Name='ServerAgent'; Service=32003; Control=32103; Type=4},
    @{Name='ServerField'; Service=32004; Control=32104; Type=3}
)
$ports = @($roles | ForEach-Object {$_.Service; $_.Control})
$listeners = @(Get-NetTCPConnection -State Listen -ErrorAction SilentlyContinue | Where-Object {$_.LocalPort -in $ports})
if ($listeners.Count) {
    $occupied = ($listeners | ForEach-Object {"$($_.LocalPort) (PID $($_.OwningProcess))"}) -join ', '
    throw "Development ports are already in use: $occupied. No service was stopped."
}
foreach ($name in @('Juver2026X64_RanUser','Juver2026X64_RanGame','Juver2026X64_RanLog','Juver2026X64_RanShop')) {
    if (!(Get-OdbcDsn -Name $name -Platform '64-bit' -DsnType User -ErrorAction SilentlyContinue)) {
        throw "Missing x64 development USER DSN: $name. Run the isolated database setup first."
    }
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$installation = & $vswhere -latest -version '[18.0,19.0)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
if (!$installation) { throw 'Visual Studio 2026 with C++ tools is required.' }
$msbuild = Join-Path $installation 'MSBuild\Current\Bin\amd64\MSBuild.exe'
& $msbuild (Join-Path $PSScriptRoot 'DevConfigGenerator.vcxproj') /t:Build /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$sourceRoot\" /p:BuildProjectReferences=false /nologo '/clp:ErrorsOnly;Summary'
if ($LASTEXITCODE -ne 0) { throw 'Build the main Release|x64 libraries before generating development configuration.' }
$configDirectory = Join-Path $runtime 'cfg'
New-Item -ItemType Directory -Path $configDirectory -Force | Out-Null
$existing = @($roles | ForEach-Object {Join-Path $configDirectory ($_.Name + '.scfg')} | Where-Object {Test-Path -LiteralPath $_})
if ($existing.Count) {
    $stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss',[Globalization.CultureInfo]::InvariantCulture)
    $backup = Join-Path $runtime "_Backup\devservercfg-$stamp"
    New-Item -ItemType Directory -Path $backup -Force | Out-Null
    foreach ($file in $existing) {Copy-Item -LiteralPath $file -Destination $backup}
}
& (Join-Path $sourceRoot '_Bin\x64\Release\DevConfigGenerator.exe') $runtime (Join-Path $sourceRoot '=Document\Server CFG')
if ($LASTEXITCODE -ne 0) { throw "Configuration generation failed with code $LASTEXITCODE." }
$manifest = [ordered]@{
    runtime = $runtime
    configurationFormat = 'CCfg VERSION7 encrypted by genuine CSerialFile'
    machineBinding = 'Generated with ServerSetting RPCID/md5 expressions; validation enabled'
    address = '127.0.0.1'
    serviceProvider = 0
    serviceProviderName = 'SP_MINCOMS (native UserInfo authentication)'
    serverGroup = 1
    serverNumber = 0
    fieldNumber = 0
    channelNumber = 0
    gameGuard = $false
    testServerMode = $false
    databaseAuthentication = 'Windows integrated authentication via isolated x64 USER DSNs'
    databaseNames = @('Juver2026X64_RanUser','Juver2026X64_RanGame','Juver2026X64_RanLog','Juver2026X64_RanShop')
    roles = $roles
    startOrder = @('ServerSession','ServerLogin','ServerAgent','ServerField')
}
[IO.File]::WriteAllText((Join-Path $configDirectory 'localdev-manifest.json'), ($manifest | ConvertTo-Json -Depth 5), [Text.UTF8Encoding]::new($false))
Write-Output 'Isolated local development configuration generated and encrypted save/load roundtrips passed.'
