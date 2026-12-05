param(
    [string]$ClientRoot='D:\Juver2010\jv2026\client',
    [string]$MasterRoot='D:\Juver2010\jv2026',
    [string]$StagingRoot='D:\Juver2010\Source\_Build\x64\AutoPilotLayoutInstall-20261105',
    [string]$BackupRoot='D:\Juver2010\Source\_Backup\AutoPilotLayout-20261105',
    [switch]$Commit,
    [ValidateRange(0,5)][int]$TestFailAfter=0
)
$ErrorActionPreference='Stop'; Set-StrictMode -Version Latest
if($TestFailAfter -gt 0){
    $testPrefix=[IO.Path]::GetFullPath($StagingRoot).TrimEnd('\')+'\'
    if(![IO.Path]::GetFullPath($ClientRoot).StartsWith($testPrefix,[StringComparison]::OrdinalIgnoreCase) -or ![IO.Path]::GetFullPath($MasterRoot).StartsWith($testPrefix,[StringComparison]::OrdinalIgnoreCase)){throw 'Fault injection is restricted to test roots inside the staging directory'}
}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()}
$prepare=Join-Path $PSScriptRoot 'Prepare-AutoPilotLayout.ps1'
$clientXml=Join-Path $ClientRoot 'data\gui\uiinnercfg06.xml'
$masterXml=Join-Path $MasterRoot 'data\gui\uiinnercfg06.xml'
$shopXml=Join-Path $ClientRoot 'data\gui\uiinnercfg04.xml'
$manifest=Join-Path $ClientRoot 'PACKAGE-MANIFEST.json'
$sums=Join-Path $ClientRoot 'SHA256SUMS.txt'
$ready=Join-Path $ClientRoot '_RCC-READY.json'
$guard=@{}
foreach($path in @($clientXml,$masterXml,$shopXml,$manifest,$sums,$ready)){
    if(!(Test-Path -LiteralPath $path -PathType Leaf)){throw ('Missing required file: '+$path)}
    $guard[$path]=Hash $path
}
$m=@(Get-Content -LiteralPath $manifest -Raw|ConvertFrom-Json)
$f=Get-Content -LiteralPath $ready -Raw|ConvertFrom-Json
if($f.manifestSHA256 -ine $guard[$manifest] -or $f.files -ne $m.Count){throw 'Client manifest/ready flag do not match'}
$ui=@($m|Where-Object {$_.file -ieq 'data\gui\uiinnercfg06.xml'})
$shop=@($m|Where-Object {$_.file -ieq 'data\gui\uiinnercfg04.xml'})
if($ui.Count -ne 1 -or $shop.Count -ne 1 -or $ui[0].sha256 -ine $guard[$clientXml]){throw 'Client bot GUI differs from manifest; reconcile pending changes first'}
$lines=@(Get-Content -LiteralPath $sums)
if($lines.Count -ne $m.Count){throw 'Client checksum row count differs from manifest'}
for($i=0;$i -lt $m.Count;++$i){if($lines[$i] -cne ($m[$i].sha256+'  '+$m[$i].file)){throw ('Checksum/manifest mismatch at row '+$i)}}
$stage=Join-Path $StagingRoot ([Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $stage -Force)
$clientOut=Join-Path $stage 'client-uiinnercfg06.xml'; $masterOut=Join-Path $stage 'master-uiinnercfg06.xml'
$null=& $prepare -InputPath $clientXml -OutputPath $clientOut
$null=& $prepare -InputPath $masterXml -OutputPath $masterOut
$ui[0].sha256=Hash $clientOut; $ui[0].bytes=(Get-Item -LiteralPath $clientOut).Length
# Preserve the current Shop XML, and refresh only its manifest entry if the
# user or Shop work already changed it without regenerating metadata.
$shop[0].sha256=$guard[$shopXml]; $shop[0].bytes=(Get-Item -LiteralPath $shopXml).Length
$manifestOut=Join-Path $stage 'PACKAGE-MANIFEST.json'; $sumsOut=Join-Path $stage 'SHA256SUMS.txt'; $readyOut=Join-Path $stage '_RCC-READY.json'
$utf8=[Text.UTF8Encoding]::new($false)
[IO.File]::WriteAllText($manifestOut,((ConvertTo-Json -InputObject $m -Depth 5)+"`n"),$utf8)
$newLines=@(foreach($row in $m){$row.sha256+'  '+$row.file})
[IO.File]::WriteAllText($sumsOut,(($newLines -join "`r`n")+"`r`n"),$utf8)
$f.manifestSHA256=Hash $manifestOut; $f.generatedUtc=[DateTime]::UtcNow.ToString('o')
$f|Add-Member -NotePropertyName autoPilotLayoutRevision -NotePropertyValue 'categorized-and-centered-macro' -Force
[IO.File]::WriteAllText($readyOut,(($f|ConvertTo-Json -Depth 8)+"`n"),$utf8)
$writes=@(
    [ordered]@{Target=$clientXml;Source=$clientOut;Backup='client-uiinnercfg06.xml'},
    [ordered]@{Target=$masterXml;Source=$masterOut;Backup='master-uiinnercfg06.xml'},
    [ordered]@{Target=$manifest;Source=$manifestOut;Backup='PACKAGE-MANIFEST.json'},
    [ordered]@{Target=$sums;Source=$sumsOut;Backup='SHA256SUMS.txt'},
    [ordered]@{Target=$ready;Source=$readyOut;Backup='_RCC-READY.json'}
)
$stagedHash=@{};foreach($w in $writes){$stagedHash[$w.Source]=Hash $w.Source}
foreach($path in $guard.Keys){if((Hash $path) -ne $guard[$path]){throw ('File changed during staging: '+$path)}}
if(!$Commit){[PSCustomObject]@{Result='STAGED';Stage=$stage;ClientXML=$stagedHash[$clientOut];MasterXML=$stagedHash[$masterOut];ShopXMLPreserved=$guard[$shopXml];Files=$writes}|ConvertTo-Json -Depth 5;return}
$backup=Join-Path $BackupRoot ([Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $backup -Force)
foreach($w in $writes){Copy-Item -LiteralPath $w.Target -Destination (Join-Path $backup $w.Backup)}
foreach($w in $writes){if((Hash $w.Target) -ne $guard[$w.Target] -or (Hash (Join-Path $backup $w.Backup)) -ne $guard[$w.Target] -or (Hash $w.Source) -ne $stagedHash[$w.Source]){throw 'File changed during backup; nothing installed'}}
if((Hash $shopXml) -ne $guard[$shopXml]){throw 'Shop GUI changed during staging; nothing installed'}
function Put([string]$from,[string]$to){
    $temp=Join-Path ([IO.Path]::GetDirectoryName($to)) ('.autopilot-'+[Guid]::NewGuid().ToString('N')+'.tmp')
    try{[IO.File]::Copy($from,$temp,$false);[IO.File]::Replace($temp,$to,[NullString]::Value)}finally{if([IO.File]::Exists($temp)){[IO.File]::Delete($temp)}}
}
$done=[Collections.Generic.List[object]]::new()
try{
    foreach($w in $writes){Put $w.Source $w.Target;$done.Add($w);if((Hash $w.Target) -ne $stagedHash[$w.Source]){throw 'Installed checksum mismatch'};if($TestFailAfter -gt 0 -and $done.Count -eq $TestFailAfter){throw 'Injected test failure'}}
    if((Hash $shopXml) -ne $guard[$shopXml]){throw 'Shop GUI changed during install'}
}catch{$e=$_;for($i=$done.Count-1;$i -ge 0;--$i){$w=$done[$i];Put (Join-Path $backup $w.Backup) $w.Target};throw $e}
[PSCustomObject]@{Result='PASS';Stage=$stage;Backup=$backup;ClientXML=$stagedHash[$clientOut];MasterXML=$stagedHash[$masterOut];ShopXMLPreserved=$guard[$shopXml]}|ConvertTo-Json -Depth 5
