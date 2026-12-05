$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$private=Join-Path $root '_Private\KeyRotation20261101'
$header=Join-Path $private 'TextKeys.generated.h'
$manifest=Join-Path $private 'text-keyset.private.json'
if(Test-Path -LiteralPath $header) {
    if(!(Test-Path -LiteralPath $manifest)){throw 'An existing generated header has no matching manifest; do not replace it.'}
    $metadata=Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json
    Write-Output ('Reusing existing private text keyset '+$metadata.KeysetId+'. Header: '+$header)
    exit 0
}
New-Item -ItemType Directory -Path $private -Force | Out-Null
$rng=[Security.Cryptography.RandomNumberGenerator]::Create()
$arrays=@();$entries=@()
try {
    foreach($family in @('NormalText11','GSText6','GSV4Text5')) {
        $file=Join-Path $private ($family+'.key.private.bin')
        if(Test-Path -LiteralPath $file){throw 'A partial keyset exists. Review it rather than silently generating replacement keys.'}
        $bytes=New-Object byte[] 32
        $rng.GetBytes($bytes)
        [IO.File]::WriteAllBytes($file,$bytes)
        $values=($bytes | ForEach-Object {'0x{0:X2}' -f $_}) -join ', '
        $arrays+=('static const unsigned char '+$family+'[32] = { '+$values+' };')
        $entries+=[pscustomobject]@{Family=$family;Bytes=32;File=$file;SHA256=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash}
        [Array]::Clear($bytes,0,$bytes.Length)
    }
} finally { $rng.Dispose() }
$content="#pragma once`r`n// Generated with the operating system CSPRNG. Preserve this private keyset for existing migrated files.`r`nnamespace JuverTextRotation20261101 {`r`n"+($arrays -join "`r`n")+"`r`n}`r`n"
[IO.File]::WriteAllText($header,$content,[Text.UTF8Encoding]::new($false))
$metadata=[pscustomobject]@{KeysetId=[Guid]::NewGuid().ToString('D');CreatedUtc=[DateTime]::UtcNow.ToString('o');NormalWireVersion=11;GSKeyVersion=6;GSWireVersion='0x47530006';GSV4KeyVersion=5;GSV4WireVersion='0x47540005';Header=$header;Keys=$entries}
$metadata | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $manifest -Encoding UTF8
Write-Output ('Generated private text keyset '+$metadata.KeysetId+'. Header: '+$header)
