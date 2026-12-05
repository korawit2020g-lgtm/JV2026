$ErrorActionPreference = 'Stop'
if (![Environment]::Is64BitProcess) { throw 'Run this script in 64-bit PowerShell.' }
foreach ($suffix in @('RanUser','RanGame','RanLog','RanShop')) {
    $name = 'Juver2026X64_' + $suffix
    $existing = Get-OdbcDsn -Name $name -DsnType User -Platform '64-bit' -ErrorAction SilentlyContinue
    if ($existing) {
        Write-Output "Existing DSN $name left unchanged."
        continue
    }
    Add-OdbcDsn -Name $name -DriverName 'SQL Native Client' -DsnType User -Platform '64-bit' -SetPropertyValue @(
        'Server=.\SQLEXPRESS', "Database=$name", 'Trusted_Connection=Yes', 'Description=Juver2026 isolated x64 test database'
    )
    Write-Output "Created 64-bit User DSN $name with Windows authentication."
}
