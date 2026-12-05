[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
$source='D:\Juver2010\Source'
$runtime='D:\Juver2010\jv2026'
$built=Join-Path $source '_Bin\x64\Release'
$audit=Join-Path $source '_Build\x64\KeyRotation'
$backup=Join-Path $source '_Backup\KeyRotation-20261101'
$names=@((Get-Content -LiteralPath (Join-Path $audit 'expected-deployment-applications.json') -Raw | ConvertFrom-Json).names)
if($names.Count -ne 39){throw 'Expected exactly39 applications.'}
$names+=@('BugTrap.dll','D3DCompiler_43.dll','D3DX9_43.dll','VirtualizerSDK64.dll')
function Assert-Regular([string]$p){
    $item=Get-Item -LiteralPath $p -Force
    if($item.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Link is not permitted: $p"}
}
function Assert-AMD64([string]$p){
    $f=[IO.File]::OpenRead($p)
    try{
        $r=New-Object IO.BinaryReader($f)
        if($r.ReadUInt16() -ne 0x5a4d){throw "Missing MZ: $p"}
        $f.Position=60;$offset=$r.ReadUInt32();$f.Position=$offset
        if($r.ReadUInt32() -ne 0x4550 -or $r.ReadUInt16() -ne 0x8664){throw "Not AMD64 PE: $p"}
    }finally{$f.Dispose()}
}
function Hash([string]$p){(Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLowerInvariant()}
Assert-Regular $runtime
$active=@(Get-CimInstance Win32_Process | Where-Object { $_.ExecutablePath -and ($_.ExecutablePath.StartsWith($runtime+'\',[StringComparison]::OrdinalIgnoreCase) -or $_.ExecutablePath.StartsWith($built+'\',[StringComparison]::OrdinalIgnoreCase)) })
if($active.Count){throw ('Close runtime applications before deployment: '+(($active.Name | Sort-Object -Unique)-join ', '))}
$receipt=Get-Content -LiteralPath (Join-Path $source '_Build\x64\AllProjects-Release-x64.json') -Raw | ConvertFrom-Json
if($receipt.Result -ne 'PASS' -or $receipt.Projects -ne 45){throw 'Full build receipt missing.'}
$images=@()
foreach($name in $names){
    $p=Join-Path $built $name;Assert-Regular $p;Assert-AMD64 $p
    $images+= [pscustomobject]@{relativePath=$name;sha256=(Hash $p)}
}
$runtimeBackup=Join-Path $backup 'RuntimeBinaries'
$rccBackup=Join-Path $backup 'OriginalRCC'
New-Item -ItemType Directory -Path $runtimeBackup,$rccBackup -Force | Out-Null
$oldImages=@()
foreach($name in $names){
    $p=Join-Path $runtime $name
    if(Test-Path -LiteralPath $p){
        Assert-Regular $p;$h=Hash $p;$to=Join-Path $runtimeBackup $name
        if(Test-Path -LiteralPath $to){if((Hash $to) -ne $h){throw "Existing original backup differs: $name"}}
        else{Copy-Item -LiteralPath $p -Destination $to}
        if((Hash $to) -ne $h){throw "Backup failed: $name"}
        $oldImages+=[pscustomobject]@{relativePath=$name;sha256=$h}
    }
}
$archives=@(Get-ChildItem -LiteralPath (Join-Path $runtime 'data') -Filter '*.rcc' -File -Recurse)
if($archives.Count -ne 8){throw 'Expected8 original RCC archives.'}
$oldArchives=@()
foreach($file in $archives){
    Assert-Regular $file.FullName;$rel=$file.FullName.Substring($runtime.Length+1);$to=Join-Path $rccBackup $rel;$h=Hash $file.FullName
    New-Item -ItemType Directory -Path (Split-Path -Parent $to) -Force | Out-Null
    if(Test-Path -LiteralPath $to){if((Hash $to) -ne $h){throw "RCC original backup differs: $rel"}}
    else{Copy-Item -LiteralPath $file.FullName -Destination $to}
    if((Hash $to) -ne $h){throw "RCC backup failed: $rel"}
    $oldArchives+=[pscustomobject]@{relativePath=$rel;sha256=$h;bytes=$file.Length}
}
[pscustomobject]@{runtimeRoot=$runtime;images=$oldImages;archives=$oldArchives} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $backup 'pre-cutover-files.private.json') -Encoding UTF8
foreach($image in $images){
    $to=Join-Path $runtime $image.relativePath
    $temp=Join-Path $runtime ('.keyset-'+[Guid]::NewGuid().ToString()+'.tmp')
    try{
        Copy-Item -LiteralPath (Join-Path $built $image.relativePath) -Destination $temp
        if((Hash $temp) -ne $image.sha256){throw 'Staged binary hash differs.'}
        if(Test-Path -LiteralPath $to){[IO.File]::Replace($temp,$to,[System.Management.Automation.Language.NullString]::Value)}else{[IO.File]::Move($temp,$to)}
        if((Hash $to) -ne $image.sha256){throw 'Installed binary hash differs.'}
    }finally{if(Test-Path -LiteralPath $temp){Remove-Item -LiteralPath $temp}}
}
$shadow=Join-Path $runtime 'dbghelp.dll'
if(Test-Path -LiteralPath $shadow){
    Assert-Regular $shadow;$to=Join-Path $runtimeBackup 'dbghelp.dll'
    if(Test-Path -LiteralPath $to){throw 'Unexpected pre-existing dbghelp backup.'}
    # The legacy x86 copy shadows the Windows x64 DLL search. Preserve it outside runtime.
    $f=[IO.File]::OpenRead($shadow)
    try{$r=New-Object IO.BinaryReader($f);$f.Position=60;$offset=$r.ReadUInt32();$f.Position=$offset+4;$machine=$r.ReadUInt16()}finally{$f.Dispose()}
    if($machine -eq 0x14c){Move-Item -LiteralPath $shadow -Destination $to}
}
$gate=[pscustomobject]@{keySetId='8d22dffd-9166-4cc3-8de6-e7a46ac5aae3';runtimeRoot=$runtime;binaries=$images;deployedUtc=[DateTime]::UtcNow.ToString('o')}
$gate | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $audit 'deployment-master-newkeys.json') -Encoding UTF8
Write-Output ('Deployed and SHA256/AMD64 verified: {0} images; original RCC backups: {1}; no applications started.' -f $images.Count,$archives.Count)
