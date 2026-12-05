[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$client=[IO.Path]::GetFullPath('D:\Juver2010\jv2026\client').TrimEnd('\')
$holdingParent=[IO.Path]::GetFullPath('D:\Juver2010\Client-X-Hold').TrimEnd('\')
$proofFile='D:\Juver2010\Source\_Build\x64\ClientDataAudit\NativeMeshPairAudit\pairs.jsonl'
$auditFile='D:\Juver2010\Source\_Build\x64\ClientDataAudit-20261102\audit.json'
$utf8=[Text.UTF8Encoding]::new($false)
function Assert-RegularTree([string]$full,[string]$root){
    $absolute=[IO.Path]::GetFullPath($full)
    if(!$absolute.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw "Path outside intended root: $absolute"}
    $cursor=Get-Item -LiteralPath $absolute -Force
    while($cursor){
        if(($cursor.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0){throw "Reparse point rejected: $($cursor.FullName)"}
        if($cursor.FullName.TrimEnd('\').Equals($root,[StringComparison]::OrdinalIgnoreCase)){return}
        $cursor=if($cursor -is [IO.FileInfo]){$cursor.Directory}else{$cursor.Parent}
    }
    throw "Root not reached: $absolute"
}
if((Resolve-Path -LiteralPath $client).ProviderPath.TrimEnd('\') -ne $client){throw 'Client path resolution mismatch'}
foreach($p in @($client,'D:\Juver2010\jv2026','D:\Juver2010')){if((Get-Item -LiteralPath $p -Force).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Root reparse point'}}
$proof=@(Get-Content -LiteralPath $proofFile|Where-Object {$_}|ForEach-Object {$_|ConvertFrom-Json})
$native=[Collections.Generic.Dictionary[string,object]]::new([StringComparer]::OrdinalIgnoreCase)
foreach($p in $proof){if($native.ContainsKey($p.plain)){throw 'Duplicate native source'};$native[$p.plain]=$p}
$audit=Get-Content -LiteralPath $auditFile -Raw|ConvertFrom-Json
$candidates=@($audit.candidates.items|Where-Object {$_.category -eq 'native-identical-plain-mesh'})
if($candidates.Count -ne 1056 -or [long](($candidates|Measure-Object bytes -Sum).Sum) -ne 271022270){throw 'Unexpected proven candidate set'}
$stamp=[DateTimeOffset]::UtcNow.ToOffset([TimeSpan]::FromHours(7)).ToString('yyyyMMdd-HHmmss',[Globalization.CultureInfo]::InvariantCulture)
$holdingRoot=Join-Path $holdingParent ($stamp+'-'+[Guid]::NewGuid().ToString('N').Substring(0,8))
$plans=[Collections.Generic.List[object]]::new()
$seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach($r in $candidates){
    if($r.file -notmatch '^data\\(skin|skeleton|object)\\.+\.x$' -or $r.keepFile -notmatch '^data\\(skin|skeleton|object)\\.+\.mxf$' -or $r.file.Split('\') -contains '..' -or $r.keepFile.Split('\') -contains '..'){throw 'Unexpected candidate path'}
    if(!$seen.Add($r.file)){throw 'Duplicate candidate'}
    $src=[IO.Path]::GetFullPath((Join-Path $client $r.file));$keep=[IO.Path]::GetFullPath((Join-Path $client $r.keepFile));$dest=[IO.Path]::GetFullPath((Join-Path $holdingRoot $r.file))
    Assert-RegularTree $src $client;Assert-RegularTree $keep $client
    if(!$dest.StartsWith($holdingRoot+'\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $dest)){throw 'Unsafe/colliding hold path'}
    $p=$native[$src]
    if(!$p -or $p.status -ne 'redundant-plain-candidate' -or !$p.nativeDecode -or !$p.byteEqual -or !$p.nativeD3DXParse -or $p.selectedEncrypted -ne $keep -or $p.plainSHA256 -ne $r.sha256 -or $p.plainSHA256 -ne $p.decodedSHA256){throw "Native proof mismatch: $src"}
    if((Get-Item -LiteralPath $src).Length -ne $r.bytes -or (Get-FileHash -LiteralPath $src -Algorithm SHA256).Hash -ne $r.sha256 -or (Get-FileHash -LiteralPath $keep -Algorithm SHA256).Hash -ne $p.encryptedSHA256){throw "Live snapshot changed: $src"}
    $plans.Add([ordered]@{file=$r.file;source=$src;held=$dest;bytes=[long]$r.bytes;sha256=$r.sha256;keepFile=$keep;keepSHA256=$p.encryptedSHA256})
}
$plannedBytes=[long]0;foreach($r in $plans){$plannedBytes += [long]$r['bytes']}
if($plannedBytes -ne 271022270){throw 'Prepared byte total mismatch'}
Write-Output ('PREFLIGHT_PASS '+$plans.Count+' proven .x files')
if(!(Test-Path -LiteralPath $holdingParent)){New-Item -ItemType Directory -Path $holdingParent|Out-Null}
if((Resolve-Path -LiteralPath $holdingParent).ProviderPath.TrimEnd('\') -ne $holdingParent -or ((Get-Item -LiteralPath $holdingParent).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Holding root resolution mismatch'}
New-Item -ItemType Directory -Path $holdingRoot|Out-Null
$plan=[ordered]@{schemaVersion=1;clientRoot=$client;holdingRoot=$holdingRoot;createdUtc=[DateTime]::UtcNow.ToString('o');proofSHA256=(Get-FileHash -LiteralPath $proofFile).Hash.ToLowerInvariant();auditSHA256=(Get-FileHash -LiteralPath $auditFile).Hash.ToLowerInvariant();files=$plans}
[IO.File]::WriteAllText((Join-Path $holdingRoot 'move-plan.json'),($plan|ConvertTo-Json -Depth 7),$utf8)
Copy-Item -LiteralPath $proofFile -Destination (Join-Path $holdingRoot 'native-proof.jsonl')
New-Item -ItemType Directory -Path (Join-Path $holdingRoot 'PreviousClientMetadata')|Out-Null
foreach($name in @('package-manifest.json','SHA256SUMS.txt','_RCC-READY.json','RCC-REPORT.json')){Copy-Item -LiteralPath (Join-Path $client $name) -Destination (Join-Path $holdingRoot ('PreviousClientMetadata\'+$name))}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Restore-HeldClientX.ps1') -Destination (Join-Path $holdingRoot 'Restore-X.ps1')
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Refresh-ClientRccManifest.cjs') -Destination (Join-Path $holdingRoot 'Refresh-ClientRccManifest.cjs')
$journal=Join-Path $holdingRoot 'move-journal.jsonl'
$moved=0
foreach($r in $plans){
    Assert-RegularTree $r.source $client;Assert-RegularTree $r.keepFile $client
    if((Get-FileHash -LiteralPath $r.source).Hash -ne $r.sha256 -or (Get-FileHash -LiteralPath $r.keepFile).Hash -ne $r.keepSHA256){throw 'File changed immediately before move'}
    $parent=Split-Path -Parent $r.held
    if(!(Test-Path -LiteralPath $parent)){New-Item -ItemType Directory -Path $parent -Force|Out-Null}
    Assert-RegularTree $parent $holdingRoot
    [IO.File]::AppendAllText($journal,(([ordered]@{event='move-intent';file=$r.file;utc=[DateTime]::UtcNow.ToString('o')}|ConvertTo-Json -Compress)+"`n"),$utf8)
    Move-Item -LiteralPath $r.source -Destination $r.held
    if((Test-Path -LiteralPath $r.source) -or (Get-Item -LiteralPath $r.held).Length -ne $r.bytes -or (Get-FileHash -LiteralPath $r.held).Hash -ne $r.sha256){throw 'Move verification failed'}
    $moved++
    [IO.File]::AppendAllText($journal,(([ordered]@{event='moved-verified';file=$r.file;utc=[DateTime]::UtcNow.ToString('o')}|ConvertTo-Json -Compress)+"`n"),$utf8)
    if($moved % 250 -eq 0){Write-Output ('MOVED '+$moved+'/'+$plans.Count)}
}
foreach($r in $plans){if((Test-Path -LiteralPath $r.source) -or !(Test-Path -LiteralPath $r.held) -or (Get-FileHash -LiteralPath $r.keepFile).Hash -ne $r.keepSHA256){throw 'Final path/MXF verification failed'}}
$receipt=[ordered]@{result='PASS';operation='Moved native-proven duplicate .x only; kept all .mxf';clientRoot=$client;holdingRoot=$holdingRoot;completedUtc=[DateTime]::UtcNow.ToString('o');files=$moved;bytes=$plannedBytes;mxfProofsPreserved=$true;runtimeFilesDeleted=0}
[IO.File]::WriteAllText((Join-Path $holdingRoot 'move-result.json'),($receipt|ConvertTo-Json -Depth 5),$utf8)
$readme="Moved only native-verified duplicate .x files from Client; all .mxf counterparts retained.`r`nRestore-X.ps1 restores held files to their original paths after SHA-256 checks; it refuses conflicting files.`r`nKeep this entire folder to restore later. move-plan.json and native-proof.jsonl preserve original evidence.`r`nNo world files were moved by this operation.`r`n"
[IO.File]::WriteAllText((Join-Path $holdingRoot 'README.txt'),$readme,$utf8)
$latest='D:\Juver2010\Source\_Build\x64\ClientDataAudit-20261102\latest-x-hold.json'
[IO.File]::WriteAllText($latest,($receipt|ConvertTo-Json -Depth 5),$utf8)
Write-Output ($receipt|ConvertTo-Json -Compress)
