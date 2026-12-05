[CmdletBinding()]
param(
    [ValidateRange(1,16)][int]$CompilerProcesses = 2,
    [ValidateRange(1,8)][int]$ParallelProjects = 3,
    [string]$MSBuild = 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe',
    [switch]$Rebuild
)
$ErrorActionPreference = 'Stop'
$source = Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot 'New-AllProjectsSolution-x64.ps1')
$log = Join-Path $source '_Build\x64\AllProjects-Release-x64.log'
$target = if ($Rebuild) { 'Rebuild' } else { 'Build' }
& $MSBuild (Join-Path $source 'RanOnline.All.VS2026.x64.sln') ("/t:$target") /p:Configuration=Release /p:Platform=x64 ("/p:CL_MPCount=$CompilerProcesses") ("/m:$ParallelProjects") /nologo '/clp:ErrorsOnly;Summary' /fl ("/flp:logfile=$log;verbosity=normal")
$result = $LASTEXITCODE
if ($result -eq 0) {
    $bkk = [TimeZoneInfo]::FindSystemTimeZoneById('SE Asia Standard Time')
    $receipt = [ordered]@{
        Result='PASS'; Configuration='Release|x64'; Projects=45; Target=$target
        Solution='RanOnline.All.VS2026.x64.sln'; MSBuild=$MSBuild
        VerifiedBangkok=[TimeZoneInfo]::ConvertTimeFromUtc([DateTime]::UtcNow,$bkk).ToString('yyyy-MM-dd HH:mm:ss',[Globalization.CultureInfo]::InvariantCulture)+' +07:00'
        Log=$log
    }
    [IO.File]::WriteAllText((Join-Path $source '_Build\x64\AllProjects-Release-x64.json'),($receipt | ConvertTo-Json),[Text.UTF8Encoding]::new($false))
}
exit $result
