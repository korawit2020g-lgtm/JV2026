[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$BaselineRoot,
    [Parameter(Mandatory=$true)][string[]]$RuntimeRoots,
    [string]$LatestRoot='D:\Juver2010\Build-x64-Latest'
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2.0
$before=Get-Content -LiteralPath (Join-Path $BaselineRoot 'BUILD-REPORT.json') -Raw | ConvertFrom-Json
$after=Get-Content -LiteralPath (Join-Path $LatestRoot 'BUILD-REPORT.json') -Raw | ConvertFrom-Json
$oldTools=@($before.Binaries | Where-Object {$_.File.StartsWith('Tools/',[StringComparison]::Ordinal)})
$newTools=@($after.Binaries | Where-Object {$_.File.StartsWith('Tools/',[StringComparison]::Ordinal)})
if($oldTools.Count -ne 34 -or $newTools.Count -ne 34){throw 'Expected the verified set of 34 tool executables.'}
$plan=@()
foreach($runtimeRootInput in $RuntimeRoots){
    $runtimeRoot=(Resolve-Path -LiteralPath $runtimeRootInput).ProviderPath.TrimEnd('\')
    if(!(Test-Path -LiteralPath $runtimeRoot -PathType Container)){throw 'Runtime root must exist.'}
    foreach($entry in $newTools){
        $name=[IO.Path]::GetFileName($entry.File)
        if($entry.File -ne ('Tools/'+$name)){throw 'Unexpected tool relative path.'}
        $old=@($oldTools | Where-Object {[string]::Equals($_.Project,$entry.Project,[StringComparison]::Ordinal)})
        if($old.Count -ne 1){throw ('Missing baseline project '+$entry.Project)}
        $destination=Join-Path $runtimeRoot $name
        if(!(Test-Path -LiteralPath $destination -PathType Leaf)){continue}
        $currentHash=(Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
        if($currentHash -ne $old[0].SHA256){throw ('Runtime file differs from the previous delivered build; preserve it: '+$destination)}
        $source=Join-Path $LatestRoot $entry.File
        if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $entry.SHA256){throw ('New tool does not match latest build report: '+$source)}
        if($currentHash -eq $entry.SHA256){continue}
        $plan+=[pscustomobject]@{Root=$runtimeRoot;Name=$name;Destination=$destination;Source=$source;OldSHA256=$currentHash;NewSHA256=$entry.SHA256}
    }
}
$running=@(Get-Process -ErrorAction SilentlyContinue | ForEach-Object {try {if($_.Path){[IO.Path]::GetFullPath($_.Path)}}catch{}})
foreach($item in $plan){if($running -contains $item.Destination){throw ('Close the running tool before updating: '+$item.Destination)}}
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss',[Globalization.CultureInfo]::InvariantCulture)+'-'+[Guid]::NewGuid().ToString('N')
foreach($rootGroup in ($plan | Group-Object Root)){
    $runtimeRoot=$rootGroup.Group[0].Root
    $backup=Join-Path $runtimeRoot ('OperatorBackups\Tools-x64\'+$stamp)
    New-Item -ItemType Directory -Path $backup -Force | Out-Null
    foreach($item in $rootGroup.Group){
        if((Get-FileHash -LiteralPath $item.Destination -Algorithm SHA256).Hash -ne $item.OldSHA256){throw ('Runtime file changed during preparation: '+$item.Destination)}
        $backupFile=Join-Path $backup $item.Name
        [IO.File]::Copy($item.Destination,$backupFile,$false)
        if((Get-FileHash -LiteralPath $backupFile -Algorithm SHA256).Hash -ne $item.OldSHA256){throw ('Backup verification failed: '+$item.Name)}
    }
    foreach($item in $rootGroup.Group){
        # Replace after all original binaries for this root have verified backups.
        $temporary=Join-Path $runtimeRoot ($item.Name+'.'+[Guid]::NewGuid().ToString('N')+'.tmp')
        [IO.File]::Copy($item.Source,$temporary,$false)
        if((Get-FileHash -LiteralPath $temporary -Algorithm SHA256).Hash -ne $item.NewSHA256){throw ('Staged tool hash mismatch: '+$item.Name)}
        [IO.File]::Replace($temporary,$item.Destination,[System.Management.Automation.Language.NullString]::Value)
        if((Get-FileHash -LiteralPath $item.Destination -Algorithm SHA256).Hash -ne $item.NewSHA256){throw ('Installed tool hash mismatch: '+$item.Name)}
    }
    [IO.File]::WriteAllText((Join-Path $backup 'update-receipt.json'),($rootGroup.Group | Select-Object Name,OldSHA256,NewSHA256 | ConvertTo-Json),[Text.UTF8Encoding]::new($false))
    [pscustomobject]@{Runtime=$runtimeRoot;UpdatedTools=$rootGroup.Count;OriginalBinaries=$backup;Result='PASS'}
}
if(!$plan.Count){Write-Output 'No matching tool files require an update.'}
