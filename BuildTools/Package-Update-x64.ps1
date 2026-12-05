[CmdletBinding()]
param(
    [ValidatePattern('^[0-9]{8}$')][string]$ReleaseTag,
    [string]$OutputParent = 'D:\Juver2010\Updates'
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
$sourceRoot = Split-Path -Parent $PSScriptRoot
$latestRoot = Join-Path (Split-Path -Parent $sourceRoot) 'Build-x64-Latest'
$binaryRoot = Join-Path $sourceRoot '_Bin\x64\Release'
$utf8 = [Text.UTF8Encoding]::new($false)
if (!$ReleaseTag) {
    $bangkok = [TimeZoneInfo]::FindSystemTimeZoneById('SE Asia Standard Time')
    $ReleaseTag = [TimeZoneInfo]::ConvertTimeFromUtc([DateTime]::UtcNow, $bangkok).ToString('yyyyMMdd', [Globalization.CultureInfo]::InvariantCulture)
}
$outputRoot = [IO.Path]::GetFullPath($OutputParent).TrimEnd('\')
if ($outputRoot -ne 'D:\Juver2010\Updates') { throw 'Expected the project Updates directory.' }

function Assert-NoLinks([string]$Path) {
    $current = [IO.Path]::GetFullPath($Path)
    while ($current) {
        if (Test-Path -LiteralPath $current) {
            if ((Get-Item -LiteralPath $current -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
                throw "Reparse point in update path: $current"
            }
        }
        $current = [IO.Path]::GetDirectoryName($current)
    }
}

function Get-Sha([string]$Path) {
    (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()
}

function Write-Json([string]$Path, $Value) {
    [IO.File]::WriteAllText($Path, (ConvertTo-Json -InputObject $Value -Depth 10) + [Environment]::NewLine, $utf8)
}

function Assert-Amd64([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    try {
        $reader = [IO.BinaryReader]::new($stream)
        if ($stream.Length -lt 64 -or $reader.ReadUInt16() -ne 0x5a4d) { throw "Invalid executable: $Path" }
        $stream.Position = 0x3c
        $offset = $reader.ReadUInt32()
        if ($offset + 26 -gt $stream.Length) { throw "Invalid PE offset: $Path" }
        $stream.Position = $offset
        if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) { throw "Expected AMD64: $Path" }
        $stream.Position = $offset + 24
        if ($reader.ReadUInt16() -ne 0x20b) { throw "Expected PE32+: $Path" }
    } finally { $stream.Dispose() }
}

Assert-NoLinks $outputRoot
Assert-NoLinks $latestRoot
$buildReceipt = Get-Content -LiteralPath (Join-Path $sourceRoot '_Build\x64\AllProjects-Release-x64.json') -Raw | ConvertFrom-Json
if ($buildReceipt.Result -ne 'PASS' -or $buildReceipt.Projects -ne 45 -or $buildReceipt.Configuration -ne 'Release|x64') {
    throw 'A successful 45-project Release x64 build is required.'
}
if ((Get-Sha (Join-Path $latestRoot 'BUILD-RESULT.json')) -ne (Get-Sha (Join-Path $sourceRoot '_Build\x64\AllProjects-Release-x64.json'))) {
    throw 'The latest distribution does not match the current build receipt.'
}
$buildReport = Get-Content -LiteralPath (Join-Path $latestRoot 'BUILD-REPORT.json') -Raw | ConvertFrom-Json
if ($buildReport.Applications -ne 39 -or @($buildReport.Binaries).Count -ne 39) { throw 'Expected 39 built applications.' }
foreach ($application in $buildReport.Binaries) {
    $name = [IO.Path]::GetFileName($application.File)
    $image = Join-Path $binaryRoot $name
    Assert-Amd64 $image
    if ((Get-Sha $image) -ne $application.SHA256) { throw "Stale build report: $name" }
}

$leaf = "Juver2026-Update-x64-$ReleaseTag"
$finalRoot = Join-Path $outputRoot $leaf
if (Test-Path -LiteralPath $finalRoot) {
    $leaf += '-' + [Guid]::NewGuid().ToString('N').Substring(0, 8)
    $finalRoot = Join-Path $outputRoot $leaf
}
$stageRoot = Join-Path $outputRoot ('.stage-' + [Guid]::NewGuid().ToString('N'))
foreach ($path in @($stageRoot, $finalRoot)) {
    if (![IO.Path]::GetFullPath($path).StartsWith($outputRoot + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Update output escaped the intended directory.'
    }
    Assert-NoLinks $path
}
[void][IO.Directory]::CreateDirectory($stageRoot)
$payloadRoot = Join-Path $stageRoot 'Files'
foreach ($role in @('Client', 'Server', 'Tools')) { [void][IO.Directory]::CreateDirectory((Join-Path $payloadRoot $role)) }

function Copy-Verified([string]$From, [string]$Relative) {
    Assert-NoLinks $From
    $sourceFile = Get-Item -LiteralPath $From -Force
    if ($sourceFile.PSIsContainer) { throw "Expected an update file: $From" }
    $destination = [IO.Path]::GetFullPath((Join-Path $payloadRoot $Relative))
    if (!$destination.StartsWith($payloadRoot + '\', [StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $destination)) {
        throw "Unsafe or duplicate update destination: $Relative"
    }
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination))
    $before = Get-Sha $From
    Copy-Item -LiteralPath $From -Destination $destination
    if ((Get-Sha $destination) -ne $before -or (Get-Sha $From) -ne $before) { throw "Copy verification failed: $Relative" }
    if ($sourceFile.Extension -in @('.exe', '.dll')) { Assert-Amd64 $destination }
}

$dlls = @('BugTrap.dll', 'D3DCompiler_43.dll', 'D3DX9_43.dll', 'VirtualizerSDK64.dll')
Copy-Verified (Join-Path $latestRoot 'Client\GameClient.exe') 'Client\GameClient.exe'
Copy-Verified (Join-Path $latestRoot 'Tools\Launcher.exe') 'Client\Launcher.exe'
foreach ($name in @('ServerSession.exe', 'ServerLogin.exe', 'ServerAgent.exe', 'ServerField.exe', 'GameClient.exe')) {
    Copy-Verified (Join-Path $latestRoot ('Server\' + $name)) ('Server\' + $name)
}
foreach ($role in @('Client', 'Server')) {
    foreach ($name in $dlls) { Copy-Verified (Join-Path $latestRoot "$role\$name") "$role\$name" }
    foreach ($name in @('uiinnercfg04.xml', 'uiinnercfg06.xml')) {
        Copy-Verified (Join-Path $latestRoot "$role\Data\GUI\$name") "$role\Data\GUI\$name"
    }
    Copy-Verified (Join-Path $latestRoot "$role\README-LIVE-SYSTEMS.txt") "$role\README-LIVE-SYSTEMS.txt"
    foreach ($file in (Get-ChildItem -LiteralPath (Join-Path $latestRoot 'Licenses') -File)) {
        Copy-Verified $file.FullName ("$role\Licenses\" + $file.Name)
    }
}
foreach ($name in @('Install-LiveSystems.ps1', 'Install-LiveShop.sql', 'ITEMSHOP-SETUP.txt')) {
    Copy-Verified (Join-Path $latestRoot "Server\Database\$name") "Server\Database\$name"
}
Copy-Verified (Join-Path $latestRoot 'Server\Tools\ServerSetting.exe') 'Server\Tools\ServerSetting.exe'
foreach ($name in $dlls) { Copy-Verified (Join-Path $latestRoot "Server\Tools\$name") "Server\Tools\$name" }
foreach ($file in (Get-ChildItem -LiteralPath (Join-Path $latestRoot 'Tools') -Recurse -File)) {
    if ($file.Name -in @('package-manifest.json', 'SHA256SUMS.txt')) { continue }
    $relative = $file.FullName.Substring((Join-Path $latestRoot 'Tools').Length + 1)
    Copy-Verified $file.FullName ('Tools\' + $relative)
}
Copy-Verified (Join-Path $latestRoot 'BUILD-RESULT.json') 'BUILD-RESULT.json'

$info = [ordered]@{
    product = 'Juver2026'; releaseTag = $ReleaseTag; architecture = 'AMD64'; configuration = 'Release|x64'
    buildVerifiedBangkok = $buildReceipt.VerifiedBangkok; projects = 45; uniqueProjectApplications = 39
    gmConsoleUserLevel = 30; offlineProtocolVersion = 2; liveShopProtocolVersion = 1
    onlinePointDefaultSeconds = 60; onlinePointDefaultAmount = 1; requiresSqlProcedureUpdate = $true
    assetKeySetId = '8d22dffd-9166-4cc3-8de6-e7a46ac5aae3'
    payload = 'Program binaries, two official GUI overlays, online-points SQL update, and tools'
}
Write-Json (Join-Path $payloadRoot 'UPDATE-INFO.json') $info
$guide = @"
Juver2026 ชุดอัปเดต Release x64 $ReleaseTag
ผลบิลด์ $($buildReceipt.VerifiedBangkok)

ชุดนี้ใช้กับการติดตั้ง x64 คีย์ปัจจุบันของโครงการ
รวม GM Console เฉพาะ Master(30), Offline HUNT/AFK, เวลาเล่นและ Online Points

วิธีลงชุดอัปเดต
1. บันทึกงาน ปิดโปรแกรมเกม เซิร์ฟเวอร์และเครื่องมือ แล้วสำรองไฟล์โปรแกรมชุดเดิม
2. เปิดโฟลเดอร์ Client หรือแตก ZIP Client นำไฟล์ภายในไปทับโฟลเดอร์ที่มี GameClient.exe ของผู้เล่น
   ตัวอย่างเครื่องนี้ D:\Juver2010\jv2026\client
3. เปิดโฟลเดอร์ Server หรือแตก ZIP Server นำไฟล์ภายในไปทับโฟลเดอร์ที่เปิด ServerSession/ServerLogin/ServerAgent/ServerField
   Server\GameClient.exe เป็นไฟล์อ้างอิง checksum ให้ใช้ไฟล์รุ่นเดียวกับฝั่งผู้เล่น
4. อัปเดต Client, ServerAgent และ ServerField จากชุดนี้ในรอบเดียวกัน เพราะระบบ Offline ใช้ protocol 2
5. บนเครื่องเซิร์ฟเวอร์ ใช้ Database\Install-LiveSystems.ps1 อัปเดต procedure สำหรับ Online Points
   ระบุ -ServerInstance และ -DatabasePrefix ให้ตรงฐานข้อมูลเดิม อ่าน Database\ITEMSHOP-SETUP.txt
6. โฟลเดอร์ Tools หรือ ZIP Tools ใช้ทับตำแหน่งติดตั้งเครื่องมือเดิม

ในแพ็กมีไฟล์ GUI ทางการ Data\GUI\uiinnercfg04.xml และ uiinnercfg06.xml สำหรับหน้าต่างล่าสุด
ค่าการเชื่อมต่อและเวอร์ชันใช้ไฟล์ตั้งค่าที่ติดตั้งไว้เดิม
ข้อมูลเกม Data/RCC/Textures ใช้ชุดเกมที่ติดตั้งไว้แล้ว

วิธีใช้ Offline
HUNT เปิด BOT ก่อน แล้วกด HUNT เพื่อให้เซิร์ฟเวอร์ล่าต่อ ใช้โควต้า 8 ชั่วโมงต่อวัน
AFK กด AFK เพื่อให้ตัวละครยืนสะสมเวลาและ Online Points
รอเซิร์ฟเวอร์ยืนยันจนเกมกลับหน้า Login แล้วจึงปิดโปรแกรมได้ เซิร์ฟเวอร์ต้องทำงานอยู่
พ้อยออนไลน์เริ่มต้น 1 พ้อยต่อ 60 วินาที ตามอัตราที่ตั้งฝั่งเซิร์ฟเวอร์
กลับเข้าบัญชีเดิมเพื่อหยุด Offline หากแจ้งว่าตัวละครเดิมยังอยู่ ให้รอบันทึกแล้วเข้าอีกครั้ง
ทดสอบ Offline ผ่าน Client ที่เชื่อมต่อเซิร์ฟเวอร์จริง

ใช้ UPDATE-MANIFEST.json และ UPDATE-SHA256SUMS.txt ตรวจไฟล์ในชุดอัปเดต
ผลตรวจครอบคลุมบิลด์ x64, โครงสร้าง PE, checksum และตัวทดสอบ native
การทดสอบเล่นจริงและ SQL จริงทำบนเครื่องเซิร์ฟเวอร์หลังติดตั้ง
"@
[IO.File]::WriteAllText((Join-Path $payloadRoot 'README-UPDATE-TH.txt'), $guide, $utf8)
foreach ($role in @('Client', 'Server', 'Tools')) {
    $roleGuide = "ส่วนอัปเดต $role — $ReleaseTag" + [Environment]::NewLine + $guide
    [IO.File]::WriteAllText((Join-Path $payloadRoot "$role\README-UPDATE-TH.txt"), $roleGuide, $utf8)
}

$forbiddenNames = @('param.ini', 'option.ini', 'cVer.bin', 'rlauncher.ini', 'package-manifest.json', 'SHA256SUMS.txt', '_RCC-READY.json')
foreach ($file in (Get-ChildItem -LiteralPath $payloadRoot -Recurse -File)) {
    Assert-NoLinks $file.FullName
    if ($file.Name -in $forbiddenNames -or $file.Extension -in @('.scfg', '.cfg', '.rcc', '.rar', '.x', '.pdb', '.obj', '.lib', '.dmp') -or
        $file.Name -match '\.private\.|\.generated\.h$') { throw "Unexpected update payload: $($file.FullName)" }
}

function Write-UpdateManifest([string]$Root) {
    $manifestPath = Join-Path $Root 'UPDATE-MANIFEST.json'
    $checksumPath = Join-Path $Root 'UPDATE-SHA256SUMS.txt'
    $rows = @(foreach ($file in (Get-ChildItem -LiteralPath $Root -Recurse -File | Sort-Object FullName)) {
        if ($file.FullName -eq $manifestPath -or $file.FullName -eq $checksumPath) { continue }
        [pscustomobject]@{ file = $file.FullName.Substring($Root.Length + 1); bytes = $file.Length; sha256 = (Get-Sha $file.FullName) }
    })
    Write-Json $manifestPath $rows
    [IO.File]::WriteAllText($checksumPath, (($rows | ForEach-Object { $_.sha256 + '  ' + $_.file }) -join [Environment]::NewLine) + [Environment]::NewLine, $utf8)
}
foreach ($role in @('Client', 'Server', 'Tools')) { Write-UpdateManifest (Join-Path $payloadRoot $role) }
Write-UpdateManifest $payloadRoot

Add-Type -AssemblyName System.IO.Compression.FileSystem
$archives = [Collections.Generic.List[object]]::new()
foreach ($role in @('Client', 'Server', 'Tools', 'All')) {
    $inputRoot = if ($role -eq 'All') { $payloadRoot } else { Join-Path $payloadRoot $role }
    $archiveName = "Juver2026-Update-$role-x64-$ReleaseTag.zip"
    $archivePath = Join-Path $stageRoot $archiveName
    [IO.Compression.ZipFile]::CreateFromDirectory($inputRoot, $archivePath, [IO.Compression.CompressionLevel]::Optimal, $false)
    $zip = [IO.Compression.ZipFile]::OpenRead($archivePath)
    $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $count = 0
    try {
        foreach ($entry in $zip.Entries) {
            if (!$entry.Name) { continue }
            $original = [IO.Path]::GetFullPath((Join-Path $inputRoot $entry.FullName))
            if (!$original.StartsWith($inputRoot + '\', [StringComparison]::OrdinalIgnoreCase) -or !$seen.Add($original)) {
                throw 'Unsafe or duplicate ZIP entry.'
            }
            $stream = $entry.Open()
            $hasher = [Security.Cryptography.SHA256]::Create()
            try { $actual = [BitConverter]::ToString($hasher.ComputeHash($stream)).Replace('-', '').ToLowerInvariant() }
            finally { $hasher.Dispose(); $stream.Dispose() }
            if ($actual -ne (Get-Sha $original) -or $entry.Length -ne (Get-Item -LiteralPath $original).Length) { throw 'ZIP entry verification failed.' }
            $count++
        }
        if ($count -ne @(Get-ChildItem -LiteralPath $inputRoot -Recurse -File).Count) { throw 'Incomplete ZIP coverage.' }
    } finally { $zip.Dispose() }
    $archives.Add([pscustomobject]@{ archive = $archiveName; role = $role; files = $count; bytes = (Get-Item -LiteralPath $archivePath).Length; sha256 = (Get-Sha $archivePath); result = 'PASS' })
}
Write-Json (Join-Path $stageRoot 'PACKAGE-VERIFICATION.json') ([ordered]@{ result = 'PASS'; build = $buildReceipt; update = $info; archives = $archives.ToArray() })
Copy-Item -LiteralPath (Join-Path $payloadRoot 'README-UPDATE-TH.txt') -Destination (Join-Path $stageRoot 'README-UPDATE-TH.txt')
Assert-NoLinks $stageRoot
Assert-NoLinks $finalRoot
if (Test-Path -LiteralPath $finalRoot) { throw 'Update destination appeared during preparation.' }
[IO.Directory]::Move($stageRoot, $finalRoot)
foreach ($archive in $archives) {
    if ((Get-Sha (Join-Path $finalRoot $archive.archive)) -ne $archive.sha256) { throw 'Promoted ZIP checksum mismatch.' }
}
[pscustomobject]@{ result = 'PASS'; directory = $finalRoot; archives = $archives.ToArray() } | ConvertTo-Json -Depth 5
