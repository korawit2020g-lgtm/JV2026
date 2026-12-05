# Install LiveShop procedures into existing catalogs. Never launches SQL or game services.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateNotNullOrEmpty()][string]$ServerInstance,
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_]{0,23}$')][string]$DatabasePrefix='Juver2026',
    [switch]$EncryptConnection,
    [switch]$TrustServerCertificate,
    [switch]$ValidateOnly
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
if($ServerInstance -match '[;\r\n\x00]'){throw 'Invalid instance.'}
$sql=[IO.File]::ReadAllText((Join-Path $PSScriptRoot 'Install-LiveShop.sql'))
foreach($role in @('User','Game','Shop')){$sql=$sql.Replace('$('+$role+'Database)',$DatabasePrefix+'_Ran'+$role)}
$sql=[regex]::Replace($sql,'(?im)^\s*:setvar[^\r\n]*(?:\r?\n|$)','')
$sql=[regex]::Replace($sql,'(?im)^\s*USE\s+\[[^\]]+\];\s*','')
if($sql -match '\$\('){throw 'Unresolved SQLCMD substitution.'}
$batches=@([regex]::Split($sql,'(?im)^\s*GO\s*(?:--[^\r\n]*)?\r?$') | Where-Object { ![string]::IsNullOrWhiteSpace($_) })
if($batches.Count -lt 10){throw 'Incomplete feature SQL.'}
if($ValidateOnly){Write-Output ('PASS: '+$batches.Count+' feature SQL batches rendered for '+$DatabasePrefix+'_RanShop. No connection made.');return}
Add-Type -AssemblyName System.Data
$builder=New-Object System.Data.SqlClient.SqlConnectionStringBuilder
$builder.DataSource=$ServerInstance;$builder.InitialCatalog=$DatabasePrefix+'_RanShop';$builder.IntegratedSecurity=$true
$builder.Encrypt=[bool]$EncryptConnection;$builder.TrustServerCertificate=[bool]$TrustServerCertificate
$builder.ConnectTimeout=15;$builder.ApplicationName='Juver2026LiveSystemsInstall'
$connection=New-Object System.Data.SqlClient.SqlConnection($builder.ConnectionString)
try{
    $connection.Open()
    $check=$connection.CreateCommand();$check.CommandText="SELECT CAST(PARSENAME(CAST(SERVERPROPERTY('ProductVersion') AS varchar(40)),4) AS int)"
    try{$version=[int]$check.ExecuteScalar()}finally{$check.Dispose()}
    if($version -lt 9){throw 'LiveShop requires SQL Server 2005 or newer.'}
    foreach($batch in $batches){$command=$connection.CreateCommand();$command.CommandText=$batch;$command.CommandTimeout=120;try{[void]$command.ExecuteNonQuery()}finally{$command.Dispose()}}
    Write-Output ('Installed LiveShop procedures for '+$DatabasePrefix+'. Existing wallet balances preserved. No services launched.')
}finally{$connection.Dispose()}
