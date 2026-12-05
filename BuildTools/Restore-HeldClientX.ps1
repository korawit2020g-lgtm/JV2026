[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$plan=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'move-plan.json') -Raw|ConvertFrom-Json
$client=[IO.Path]::GetFullPath($plan.clientRoot).TrimEnd('\');$holding=[IO.Path]::GetFullPath($plan.holdingRoot).TrimEnd('\')
if($client -ne 'D:\Juver2010\jv2026\client' -or $holding -ne [IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\')){throw 'Restore roots mismatch'}
foreach($rootPath in @($client,$holding)){
 $ancestor=Get-Item -LiteralPath $rootPath -Force
 while($ancestor){if($ancestor.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Restore root ancestor is a reparse point'};$ancestor=$ancestor.Parent}
}
function Assert-Safe([string]$file,[string]$root){
 $p=[IO.Path]::GetFullPath($file)
 if(!$p.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Restore path outside intended root'}
 $cursor=Get-Item -LiteralPath $p -Force
 while($cursor){if($cursor.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Restore refuses reparse points'};if($cursor.FullName.TrimEnd('\') -eq $root){return};$cursor=if($cursor -is [IO.FileInfo]){$cursor.Directory}else{$cursor.Parent}}
 throw 'Restore root not reached'
}
$pending=@()
foreach($r in $plan.files){
 if([IO.Path]::GetFullPath($r.source) -ne [IO.Path]::GetFullPath((Join-Path $client $r.file)) -or [IO.Path]::GetFullPath($r.held) -ne [IO.Path]::GetFullPath((Join-Path $holding $r.file)) -or $r.file -notmatch '^data\\(skin|skeleton|object)\\.+\.x$'){throw 'Restore plan path mismatch'}
 if(Test-Path -LiteralPath $r.source){Assert-Safe $r.source $client;if((Get-FileHash -LiteralPath $r.source).Hash -ne $r.sha256){throw "Existing source conflict: $($r.source)"};continue}
 Assert-Safe $r.held $holding
 if((Get-Item -LiteralPath $r.held).Length -ne $r.bytes -or (Get-FileHash -LiteralPath $r.held).Hash -ne $r.sha256){throw 'Held file proof mismatch'}
 $pending+=$r
}
foreach($r in $pending){
 $parent=Split-Path -Parent $r.source
 if(!(Test-Path -LiteralPath $parent)){New-Item -ItemType Directory -Path $parent -Force|Out-Null}
 Assert-Safe $parent $client;Assert-Safe $r.held $holding
 if(Test-Path -LiteralPath $r.source){throw 'Source appeared during restore'}
 Move-Item -LiteralPath $r.held -Destination $r.source
 if((Get-FileHash -LiteralPath $r.source).Hash -ne $r.sha256){throw 'Restored SHA-256 mismatch'}
}
& node (Join-Path $PSScriptRoot 'Refresh-ClientRccManifest.cjs') $client $holding 'restored-x'
if($LASTEXITCODE -ne 0){throw 'Files restored; package metadata refresh failed'}
Write-Output ('RESTORED '+$pending.Count+' files')
