$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root=Join-Path 'D:\Juver2010\Source\_Build\x64' ('AutoPilotInstallTest-'+[Guid]::NewGuid().ToString('N'))
$installer=Join-Path $PSScriptRoot 'Install-AutoPilotLayout.ps1'
$original='D:\Juver2010\jv2026\client\data\gui\uiinnercfg06.xml'
$utf8=[Text.UTF8Encoding]::new($false)
function Hash([string]$p){(Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLowerInvariant()}
function MakeFixture([int]$number){
    $base=Join-Path $root ('case'+$number);$c=Join-Path $base 'client';$master=Join-Path $base 'master'
    foreach($folder in @((Join-Path $c 'data\gui'),(Join-Path $master 'data\gui'))){[void](New-Item -ItemType Directory -Path $folder -Force)}
    Copy-Item -LiteralPath $original -Destination (Join-Path $c 'data\gui\uiinnercfg06.xml')
    Copy-Item -LiteralPath $original -Destination (Join-Path $master 'data\gui\uiinnercfg06.xml')
    $shop=Join-Path $c 'data\gui\uiinnercfg04.xml'
    [IO.File]::WriteAllText($shop,'<INTERFACE><!-- preserve shop edits --></INTERFACE>',$utf8)
    $ui=Join-Path $c 'data\gui\uiinnercfg06.xml'
    $m=@([ordered]@{file='data\gui\uiinnercfg06.xml';bytes=(Get-Item $ui).Length;sha256=(Hash $ui)},[ordered]@{file='data\gui\uiinnercfg04.xml';bytes=10;sha256=('f'*64)})
    $manifest=Join-Path $c 'PACKAGE-MANIFEST.json';[IO.File]::WriteAllText($manifest,((ConvertTo-Json -InputObject $m -Depth 5)+"`n"),$utf8)
    [IO.File]::WriteAllText((Join-Path $c 'SHA256SUMS.txt'),((@($m|ForEach-Object {$_.sha256+'  '+$_.file}) -join "`r`n")+"`r`n"),$utf8)
    [IO.File]::WriteAllText((Join-Path $c '_RCC-READY.json'),(([ordered]@{files=2;manifestSHA256=(Hash $manifest);generatedUtc='old'}|ConvertTo-Json)+"`n"),$utf8)
    return @{Client=$c;Master=$master;Shop=$shop;UI=$ui}
}
$passed=0
for($n=1;$n -le 5;++$n){
    $fixture=MakeFixture $n;$paths=@($fixture.UI,(Join-Path $fixture.Master 'data\gui\uiinnercfg06.xml'),(Join-Path $fixture.Client 'PACKAGE-MANIFEST.json'),(Join-Path $fixture.Client 'SHA256SUMS.txt'),(Join-Path $fixture.Client '_RCC-READY.json'),$fixture.Shop)
    $before=@{};foreach($p in $paths){$before[$p]=Hash $p}
    try{& $installer -ClientRoot $fixture.Client -MasterRoot $fixture.Master -StagingRoot $root -BackupRoot (Join-Path $root 'backup') -Commit -TestFailAfter $n | Out-Null;throw 'Expected injected failure'}catch{if($_.Exception.Message -notlike '*Injected test failure*'){throw}}
    foreach($p in $paths){if((Hash $p) -ne $before[$p]){throw ('Rollback mismatch after step '+$n+': '+$p)}}
    ++$passed
}
$fixture=MakeFixture 6;$shopHash=Hash $fixture.Shop
$result=& $installer -ClientRoot $fixture.Client -MasterRoot $fixture.Master -StagingRoot $root -BackupRoot (Join-Path $root 'backup') -Commit | ConvertFrom-Json
if($result.Result -ne 'PASS' -or (Hash $fixture.Shop) -ne $shopHash){throw 'Successful install changed shop XML'}
$manifest=Join-Path $fixture.Client 'PACKAGE-MANIFEST.json';$rows=@(Get-Content -Raw $manifest|ConvertFrom-Json);$flag=Get-Content -Raw (Join-Path $fixture.Client '_RCC-READY.json')|ConvertFrom-Json
$ui=@($rows|Where-Object {$_.file -ieq 'data\gui\uiinnercfg06.xml'});$shop=@($rows|Where-Object {$_.file -ieq 'data\gui\uiinnercfg04.xml'})
if($flag.manifestSHA256 -ne (Hash $manifest) -or $ui[0].sha256 -ne (Hash $fixture.UI) -or $shop[0].sha256 -ne $shopHash){throw 'Successful install manifest inconsistent'}
[PSCustomObject]@{Result='PASS';RollbackCases=$passed;SuccessfulInstall=$true;ShopXMLPreserved=$true;ShopManifestRefreshed=$true;Fixture=$root}|ConvertTo-Json -Compress
