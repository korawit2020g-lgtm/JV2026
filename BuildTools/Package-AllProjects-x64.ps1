[CmdletBinding()]
param(
    [string]$Destination = 'D:\Juver2010\Build-x64-Latest',
    [string]$MSBuild = 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe',
    [switch]$SkipArchives
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2.0
$source = Split-Path -Parent $PSScriptRoot
$binary = Join-Path $source '_Bin\x64\Release'
$previous = Join-Path (Split-Path -Parent $source) 'Packages\Juver2026-x64'
$runtime = Join-Path (Split-Path -Parent $source) 'jv2026'
$parameterCodec = Join-Path $source '_Build\x64\ActualFormatInterop\RuntimeParamInterop.exe'
# Package only after the master migration, never from the isolated dev profile
# or the previous package's legacy-key parameter copies.
foreach ($name in @('param.ini','option.ini','cVer.bin')) {
    $inputFile = Get-Item -LiteralPath (Join-Path $runtime $name)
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
$buildReceiptPath = Join-Path $source '_Build\x64\AllProjects-Release-x64.json'
$buildReceipt = Get-Content -LiteralPath $buildReceiptPath -Raw | ConvertFrom-Json
if ($buildReceipt.Result -ne 'PASS' -or $buildReceipt.Configuration -ne 'Release|x64' -or $buildReceipt.Projects -ne 45) { throw 'Build all 45 projects successfully before packaging.' }
$destinationRoot = [IO.Path]::GetFullPath($Destination).TrimEnd('\')
if ((Split-Path -Leaf $destinationRoot) -ne 'Build-x64-Latest') { throw 'Expected destination folder name Build-x64-Latest.' }
if (Test-Path -LiteralPath $destinationRoot) {
    $destinationItem = Get-Item -LiteralPath $destinationRoot
    if (!$destinationItem.PSIsContainer -or ($destinationItem.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Destination must be a regular directory.' }
    if (@(Get-ChildItem -LiteralPath $destinationRoot -Force).Count) { throw 'Destination must be empty so stale files cannot enter the latest package. Preserve the previous folder under another name first.' }
}
if (!(Test-Path -LiteralPath $MSBuild)) { throw 'VS2026 MSBuild is required.' }
$solution = [IO.File]::ReadAllText((Join-Path $source 'RanOnline.All.VS2026.x64.sln'))
$projects = [regex]::Matches($solution, 'Project\("\{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942\}"\) = "([^"]+)", "([^"]+)", "(\{[^}]+\})"')
if ($projects.Count -ne 45) { throw 'Expected all 45 C++ projects.' }
$applications = @()
foreach ($project in $projects) {
    $projectPath = Join-Path $source $project.Groups[2].Value
    $query = & $MSBuild $projectPath /nologo /p:Configuration=Release /p:Platform=x64 ("/p:SolutionDir=$source\") -getProperty:TargetPath,ConfigurationType,PlatformToolset,Platform,Configuration
    if ($LASTEXITCODE -ne 0) { throw "Cannot evaluate $projectPath" }
    $properties = (($query -join "`n") | ConvertFrom-Json).Properties
    if ($properties.Platform -ne 'x64' -or $properties.PlatformToolset -ne 'v145') { throw "Unexpected build configuration for $projectPath" }
    if ($properties.ConfigurationType -eq 'Application') {
        if (!(Test-Path -LiteralPath $properties.TargetPath)) { throw "Missing built executable: $($properties.TargetPath)" }
        $applications += [pscustomobject]@{ Project=$project.Groups[1].Value; ProjectFile=$project.Groups[2].Value; Path=$properties.TargetPath }
    } elseif ($properties.ConfigurationType -ne 'StaticLibrary') { throw "Unexpected project type: $projectPath" }
}
if ($applications.Count -ne 39) { throw "Expected 39 applications, found $($applications.Count)." }
New-Item -ItemType Directory -Path $destinationRoot -Force | Out-Null
if ((Get-Item -LiteralPath $destinationRoot).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Destination cannot be a link.' }
Copy-Item -LiteralPath $buildReceiptPath -Destination (Join-Path $destinationRoot 'BUILD-RESULT.json') -Force
foreach ($name in @('Client','Server','Licenses')) {
    Copy-Item -LiteralPath (Join-Path $previous $name) -Destination $destinationRoot -Recurse -Force
}
foreach ($role in @('Client','Server')) {
    foreach ($name in @('param.ini','option.ini','cVer.bin')) {
        Copy-Item -LiteralPath (Join-Path $runtime $name) -Destination (Join-Path $destinationRoot "$role\$name") -Force
    }
}
Copy-Item -LiteralPath $parameterCodec -Destination (Join-Path $destinationRoot 'Client\Tools\RuntimeParamCodec.exe') -Force
$dlls = @('BugTrap.dll','D3DX9_43.dll','D3DCompiler_43.dll','VirtualizerSDK64.dll')
$main = @('GameClient','ServerSession','ServerLogin','ServerAgent','ServerField')
$toolsRoot = Join-Path $destinationRoot 'Tools'
New-Item -ItemType Directory -Path $toolsRoot -Force | Out-Null
foreach ($app in $applications) {
    if ($app.Project -in $main) {
        $role = if ($app.Project -eq 'GameClient') { 'Client' } else { 'Server' }
        Copy-Item -LiteralPath $app.Path -Destination (Join-Path $destinationRoot $role) -Force
        if ($app.Project -eq 'GameClient') { Copy-Item -LiteralPath $app.Path -Destination (Join-Path $destinationRoot 'Server') -Force }
    } else { Copy-Item -LiteralPath $app.Path -Destination $toolsRoot -Force }
}
foreach ($role in @('Client','Server','Tools')) {
    foreach ($dll in $dlls) { Copy-Item -LiteralPath (Join-Path $binary $dll) -Destination (Join-Path $destinationRoot $role) -Force }
}
$repairHelper = Join-Path $PSScriptRoot 'Repair-TyrannyConfig.ps1'
if (Test-Path -LiteralPath $repairHelper) {
    $repairRoot = Join-Path $toolsRoot 'RuntimeRepairs'
    New-Item -ItemType Directory -Path $repairRoot -Force | Out-Null
    Copy-Item -LiteralPath $repairHelper -Destination $repairRoot -Force
    Copy-Item -LiteralPath $parameterCodec -Destination (Join-Path $repairRoot 'RuntimeParamCodec.exe') -Force
}
# Keep the portable ServerSetting copy alongside its destination-machine setup scripts.
Copy-Item -LiteralPath (Join-Path $binary 'ServerSetting.exe') -Destination (Join-Path $destinationRoot 'Server\Tools') -Force
# Live feature overlay accompanies the matching client/server protocol build.
$liveSource=Join-Path $PSScriptRoot 'LiveSystems'
foreach($role in @('Client','Server')){
    $guiTarget=Join-Path $destinationRoot ($role+'\Data\GUI')
    New-Item -ItemType Directory -Path $guiTarget -Force | Out-Null
    foreach($name in @('uiinnercfg04.xml','uiinnercfg06.xml')){
        Copy-Item -LiteralPath (Join-Path $runtime ('Data\GUI\'+$name)) -Destination (Join-Path $guiTarget $name) -Force
    }
    Copy-Item -LiteralPath (Join-Path $liveSource 'README-LIVE-SYSTEMS.txt') -Destination (Join-Path $destinationRoot ($role+'\README-LIVE-SYSTEMS.txt')) -Force
}
foreach($name in @('Install-LiveSystems.ps1','Install-LiveShop.sql','ITEMSHOP-SETUP.txt')){
    Copy-Item -LiteralPath (Join-Path $liveSource $name) -Destination (Join-Path $destinationRoot ('Server\Database\'+$name)) -Force
}
Copy-Item -LiteralPath (Join-Path $liveSource 'README-LIVE-SYSTEMS.txt') -Destination (Join-Path $destinationRoot 'README-LIVE-SYSTEMS.txt') -Force
Copy-Item -LiteralPath (Join-Path $liveSource 'README-LIVE-SYSTEMS.txt') -Destination (Join-Path $toolsRoot 'README-LIVE-SYSTEMS.txt') -Force
$bkk = [TimeZoneInfo]::FindSystemTimeZoneById('SE Asia Standard Time')
$verifiedAt = [TimeZoneInfo]::ConvertTimeFromUtc([DateTime]::UtcNow,$bkk).ToString('yyyy-MM-dd HH:mm:ss',[Globalization.CultureInfo]::InvariantCulture) + ' +07:00'
$report = foreach ($app in ($applications | Sort-Object Project)) {
    $file = Get-Item -LiteralPath $app.Path
    $role = if ($app.Project -eq 'GameClient') { 'Client' } elseif ($app.Project -in $main) { 'Server' } else { 'Tools' }
    [pscustomobject]@{
        Project=$app.Project
        File="$role/$($file.Name)"
        Architecture='AMD64 (0x8664)'
        Configuration='Release|x64'
        Toolset='VS2026 v145'
        ModifiedBangkok=[TimeZoneInfo]::ConvertTimeFromUtc($file.LastWriteTimeUtc,$bkk).ToString('yyyy-MM-dd HH:mm:ss',[Globalization.CultureInfo]::InvariantCulture)
        Bytes=$file.Length
        SHA256=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
    }
}
$report | Export-Csv -LiteralPath (Join-Path $destinationRoot 'BUILD-REPORT.csv') -NoTypeInformation -Encoding utf8
$report | Where-Object {$_.Project -notin $main} | Export-Csv -LiteralPath (Join-Path $toolsRoot 'BUILD-REPORT.csv') -NoTypeInformation -Encoding utf8
Copy-Item -LiteralPath (Join-Path $destinationRoot 'Licenses') -Destination $toolsRoot -Recurse -Force
$receipt = [ordered]@{ VerifiedBangkok=$verifiedAt; Solution='RanOnline.All.VS2026.x64.sln'; Projects=45; Applications=39; MainApplications=5; ToolApplications=34; Binaries=$report }
[IO.File]::WriteAllText((Join-Path $destinationRoot 'BUILD-REPORT.json'),($receipt | ConvertTo-Json -Depth 5),[Text.UTF8Encoding]::new($false))
$toolsReadme = @'
เครื่องมือทั้งหมดในโฟลเดอร์นี้เป็น Release x64 จาก VS2026
รวม Editor, FileCrypt, GMTool, ServerSetting, ServerManager, HWDetect,
PatchBuilder, Launcher, RanClient, GameViewer, GameEmulator และ MiniA
ดูชื่อไฟล์จริง เวลาบิลด์ และ SHA256 ใน BUILD-REPORT.csv

หากเครื่องมือต้องการ data/textures ให้ใช้ข้อมูลเกมเดิมที่ตรงรุ่นบนสำเนาทำงาน
และเลือกพาธข้อมูลผ่านหน้าตั้งค่าของเครื่องมือนั้น ไม่รวมข้อมูลเกมขนาดใหญ่ในแพ็กนี้
อย่าคัดลอก DLL/EXE 32 บิตเก่ามาทับชุดนี้
ServerSetting สำหรับตั้งค่าบนเครื่องเซิร์ฟเวอร์ ให้ใช้ Server\Tools และอ่าน README ในนั้น
RuntimeRepairs\Repair-TyrannyConfig.ps1 ใช้ตรวจ/ซ่อมตาราง Tyranny ให้ตรงรูปแบบหกช่อง
เรียกด้วย -GameRoot พาธเกม เพื่อตรวจอย่างเดียว; ใช้ -Apply เมื่อจะซ่อมและสำรองต้นฉบับ
การบิลด์และตรวจไฟล์ผ่านไม่ได้ยืนยันว่าทุก workflow ของเครื่องมือผ่านการทดสอบกับข้อมูลจริง
ไม่มีการเปิดเกม เซิร์ฟเวอร์ หรือเชื่อมต่อฐานข้อมูลระหว่างจัดแพ็กนี้
'@
[IO.File]::WriteAllText((Join-Path $toolsRoot 'README-TH.txt'),$toolsReadme,[Text.UTF8Encoding]::new($false))
$readme = @"
Juver2026 — Client / Server / Tools — VS2026 Release x64
ตรวจชุดไฟล์เมื่อ: $verifiedAt

Client : GameClient.exe พร้อม DLL และเครื่องมือตั้งค่าฝั่ง Client
Server : ServerSession, ServerLogin, ServerAgent, ServerField พร้อม Database/Tools
Tools  : เครื่องมือ 34 โปรแกรมจากทุกโปรเจกต์ที่เหลือใน RanOnline.sln

ชุดนี้รวมการแก้ HUD ที่ยังสร้างไม่ครบ และตัวอ่าน/เขียน material ของเอฟเฟกต์
ให้ใช้ขนาดข้อมูล Win32 เดิมบนโปรแกรม x64 โดยเก็บตัวชี้ขณะรันเป็น native x64
Tools\RuntimeRepairs มีเครื่องมือตรวจ/ซ่อมตาราง Tyranny แบบสำรองต้นฉบับ

BUILD-REPORT.csv และ BUILD-REPORT.json ระบุชื่อโปรเจกต์ ชื่อ EXE จริง
เวลาบิลด์ตามเวลาไทย ขนาดไฟล์ และ SHA256 ของทั้ง 39 โปรแกรม
SHA256SUMS.txt ใช้ตรวจชุดไฟล์หลังคัดลอก

ไม่มีการสตาร์ตเกมหรือเซิร์ฟเวอร์ระหว่างการจัดชุดนี้
ต้องคัดลอก data/textures/sounds/Font/setup ที่ต้องใช้จากข้อมูลเดิม D:\Juver2010\jv2026
ZIP ไม่รวมข้อมูลเกมขนาดใหญ่ ไม่รวมฐานข้อมูลผู้เล่นหรือ CFG ที่ผูกกับเครื่องบิลด์
อย่าคัดลอก EXE/DLL 32 บิตเก่าทับชุดนี้ โดยเฉพาะ dbghelp.dll

ก่อนรันบนเครื่องปลายทาง อ่าน Client\README-TH.txt และ Server\README-TH.txt
ตั้งค่า IP/พอร์ต เวอร์ชัน ฐานข้อมูล ODBC64 และสร้าง CFG/Build Hash บนเครื่องปลายทาง
ถ้าเปิด GameGuard ต้องมี SDK2 backend x64 จากผู้ขายที่เข้ากันจริง ชุดนี้ไม่รวม backend นั้น
Server\GameClient.exe เป็นไฟล์อ้างอิง checksum ไม่ใช่โปรแกรมที่ต้องเปิดบนเซิร์ฟเวอร์

Source solution สำหรับบิลด์ครบทุกโปรเจกต์:
D:\Juver2010\Source\RanOnline.All.VS2026.x64.sln
ผลบิลด์ต้นทาง: D:\Juver2010\Source\_Bin\x64\Release
ทุก EXE/DLL ในแพ็กตรวจ PE เป็น AMD64 (0x8664)
ยังไม่ได้ทดสอบเล่นจริงบนเครื่องเซิร์ฟเวอร์ปลายทางหรือทุก workflow ของเครื่องมือ
"@
[IO.File]::WriteAllText((Join-Path $destinationRoot 'README-TH.txt'),$readme,[Text.UTF8Encoding]::new($false))
$forbidden = @('dev-credentials.json','.launch-argument.txt','.client-launch-argument.txt','.operator-configured.json','setup-state.json','localdev-manifest.json','devservers-processes.json')
if (@(Get-ChildItem -LiteralPath $destinationRoot -Recurse -Directory -Force | Where-Object {$_.Name -in @('OperatorBackups','_Private')}).Count) { throw 'OperatorBackups and private key source directories must never enter the portable kit.' }
foreach ($file in (Get-ChildItem -LiteralPath $destinationRoot -Recurse -File -Force)) {
    if ($file.Name -in $forbidden -or $file.Name -match '\.private(?:\.|$)|\.generated\.h$' -or $file.Extension -in @('.scfg','.pdb','.obj','.ilk','.lib','.exp')) { throw "Unexpected file in package: $($file.FullName)" }
    if ($file.Extension -in @('.exe','.dll')) {
        $bytes = [IO.File]::ReadAllBytes($file.FullName)
        if ($bytes.Length -lt 64 -or [BitConverter]::ToUInt16($bytes,0) -ne 0x5A4D) { throw "Invalid PE: $($file.FullName)" }
        $pe = [BitConverter]::ToInt32($bytes,0x3c)
        if ($pe -lt 0 -or $pe+6 -gt $bytes.Length -or [BitConverter]::ToUInt32($bytes,$pe) -ne 0x4550 -or [BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x8664) { throw "Not an AMD64 binary: $($file.FullName)" }
    }
}
function Write-Manifests([string]$Root) {
    $manifest = @(foreach ($file in (Get-ChildItem -LiteralPath $Root -Recurse -File -Force | Where-Object {$_.Name -notin @('SHA256SUMS.txt','package-manifest.json')} | Sort-Object FullName)) {
        [pscustomobject]@{File=$file.FullName.Substring($Root.Length+1).Replace('\','/'); Bytes=$file.Length; SHA256=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash}
    })
    [IO.File]::WriteAllText((Join-Path $Root 'package-manifest.json'),($manifest | ConvertTo-Json -Depth 4),[Text.UTF8Encoding]::new($false))
    $lines = ($manifest | ForEach-Object {"$($_.SHA256)  $($_.File)"}) -join "`r`n"
    [IO.File]::WriteAllText((Join-Path $Root 'SHA256SUMS.txt'),$lines+"`r`n",[Text.UTF8Encoding]::new($false))
}
foreach ($role in @('Client','Server','Tools')) { Write-Manifests (Join-Path $destinationRoot $role) }
Write-Manifests $destinationRoot
if (!$SkipArchives) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archiveRoot = Join-Path (Split-Path -Parent $source) 'Packages'
    $archives = @()
    foreach ($role in @('Client','Server','Tools','All')) {
        $zip = Join-Path $archiveRoot "Juver2026-$role-x64-Latest.zip"
        $tempZip = $zip + '.' + [Guid]::NewGuid().ToString('N') + '.tmp'
        $inputRoot = if ($role -eq 'All') {$destinationRoot} else {Join-Path $destinationRoot $role}
        [IO.Compression.ZipFile]::CreateFromDirectory($inputRoot,$tempZip,[IO.Compression.CompressionLevel]::Optimal,$false)
        $archive = [IO.Compression.ZipFile]::OpenRead($tempZip)
        try {
            foreach ($entry in $archive.Entries) {
                if (!$entry.Name) { continue }
                $stream = $entry.Open()
                $sha = [Security.Cryptography.SHA256]::Create()
                try {$actual = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','')} finally {$sha.Dispose();$stream.Dispose()}
                $expected = (Get-FileHash -LiteralPath (Join-Path $inputRoot $entry.FullName) -Algorithm SHA256).Hash
                if ($actual -ne $expected) { throw "ZIP entry hash mismatch: $($entry.FullName)" }
            }
            $entryCount = $archive.Entries.Count
        } finally { $archive.Dispose() }
        Move-Item -LiteralPath $tempZip -Destination $zip -Force
        $archives += [pscustomobject]@{Archive=$zip;Files=$entryCount;Bytes=(Get-Item -LiteralPath $zip).Length;SHA256=(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash;Result='PASS'}
    }
    [IO.File]::WriteAllText((Join-Path $archiveRoot 'LATEST-X64-VERIFICATION.json'),($archives | ConvertTo-Json -Depth 4),[Text.UTF8Encoding]::new($false))
    $archives | Format-Table Archive,Files,Bytes,Result -AutoSize
}
Write-Output "Prepared 39 AMD64 applications (5 main + 34 tools): $destinationRoot"
