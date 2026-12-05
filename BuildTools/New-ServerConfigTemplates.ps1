# Generates plaintext input templates only. Use ServerSetting on the destination
# server to build genuine machine hashes and save encrypted VERSION7 .scfg files.
[CmdletBinding()]
param(
    [string]$RuntimeRoot=(Split-Path -Parent $PSScriptRoot),
    [Parameter(Mandatory=$true)][Net.IPAddress]$ServerIP,
    [Net.IPAddress]$SessionIP,
    [ValidateRange(1,19)][int]$ServerGroup=1,
    [ValidateRange(0,2147483647)][int]$ServerVersion=1,
    [ValidateRange(0,2147483647)][int]$PatchVersion=1,
    [ValidateRange(1,65535)][int]$SessionPort=32001,
    [ValidateRange(1,65535)][int]$LoginPort=32002,
    [ValidateRange(1,65535)][int]$AgentPort=32003,
    [ValidateRange(1,65535)][int]$FieldPort=32004,
    [ValidateRange(1,65535)][int]$SessionControlPort=32101,
    [ValidateRange(1,65535)][int]$LoginControlPort=32102,
    [ValidateRange(1,65535)][int]$AgentControlPort=32103,
    [ValidateRange(1,65535)][int]$FieldControlPort=32104,
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_]{0,23}$')][string]$DatabasePrefix='Juver2026',
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_]{0,31}$')][string]$UserDSN,
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_]{0,31}$')][string]$GameDSN,
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_]{0,31}$')][string]$LogDSN,
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_]{0,31}$')][string]$ShopDSN,
    [bool]$GameGuardAuth=$true,
    [switch]$Force
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2.0
if(!$SessionIP){$SessionIP=$ServerIP}
foreach($address in @($ServerIP,$SessionIP)){
    if($address.AddressFamily -ne [Net.Sockets.AddressFamily]::InterNetwork){throw 'The native server config requires IPv4 addresses.'}
    if($address.Equals([Net.IPAddress]::Any) -or $address.Equals([Net.IPAddress]::Broadcast)){
        throw 'Use a concrete server IPv4 address, not 0.0.0.0 or broadcast.'
    }
}
$RuntimeRoot=(Resolve-Path -LiteralPath $RuntimeRoot).ProviderPath
if(!(Test-Path -LiteralPath $RuntimeRoot -PathType Container)){throw 'RuntimeRoot must be an existing Server directory.'}
$ports=@($SessionPort,$LoginPort,$AgentPort,$FieldPort,$SessionControlPort,$LoginControlPort,$AgentControlPort,$FieldControlPort)
if(@($ports | Select-Object -Unique).Count -ne $ports.Count){throw 'The eight service/control ports must be distinct for this single-machine topology.'}
if(!$UserDSN){$UserDSN=$DatabasePrefix+'_RanUser'}
if(!$GameDSN){$GameDSN=$DatabasePrefix+'_RanGame'}
if(!$LogDSN){$LogDSN=$DatabasePrefix+'_RanLog'}
if(!$ShopDSN){$ShopDSN=$DatabasePrefix+'_RanShop'}
$roles=@(
    @{Name='ServerSession';Type=2;Port=$SessionPort;Control=$SessionControlPort},
    @{Name='ServerLogin';Type=1;Port=$LoginPort;Control=$LoginControlPort},
    @{Name='ServerAgent';Type=4;Port=$AgentPort;Control=$AgentControlPort},
    @{Name='ServerField';Type=3;Port=$FieldPort;Control=$FieldControlPort}
)
$output=Join-Path $RuntimeRoot 'Tools\ConfigTemplates'
foreach($role in $roles){
    $file=Join-Path $output ($role.Name+'.cfg')
    if((Test-Path -LiteralPath $file) -and !$Force){throw 'A template already exists. Review it or explicitly use -Force to regenerate all four templates.'}
}
[void](New-Item -ItemType Directory -Force -Path $output)
$guard=[int]$GameGuardAuth
foreach($role in $roles){
    $lines=@(
        '// Portable operator input. No hardware hashes or credentials are included.',
        '// Import on the destination server, click Build Hash, review every tab,',
        '// then Save the encrypted .scfg into the destination Server\cfg directory.',
        ('server_name Juver2026_'+$role.Name),
        ('server_version '+$ServerVersion),('patch_version '+$PatchVersion),
        ('server_ip '+$ServerIP),
        ('server_type '+$role.Type),
        ('server_service_port '+$role.Port),
        ('server_control_port '+$role.Control),
        ('server_group '+$ServerGroup),
        'server_number 0','server_field 0','server_channel 0','server_channel_number 1',
        'server_max_client 140','server_max_channel_client 140',
        'service_provider 0','language_set 0','max_thread 2','use_event_thread 0',
        'testserver 0','heartbeat 1','adult 0','pk 1','pkless 0',
        ('gameguard '+$guard),
        'use_ip_proxy 0',
        ('session_server Juver2026Session '+$SessionIP+' '+$SessionPort),
        ('login_server Juver2026Login '+$ServerIP+' '+$LoginPort+' '+$LoginControlPort),
        ('agent_server Juver2026Agent '+$ServerIP),
        ('field_server 0 0 Juver2026Field '+$ServerIP+' '+$FieldPort),
        ('user_odbc_name '+$UserDSN),('user_odbc_database '+$DatabasePrefix+'_RanUser'),
        'user_odbc_pool_size 1','user_odbc_response_time 5',
        ('game_odbc_name '+$GameDSN),('game_odbc_database '+$DatabasePrefix+'_RanGame'),
        'game_odbc_pool_size 1','game_odbc_response_time 5',
        ('log_odbc_name '+$LogDSN),('log_odbc_database '+$DatabasePrefix+'_RanLog'),
        'log_odbc_pool_size 1','log_odbc_response_time 5',
        ('shop_odbc_name '+$ShopDSN),('shop_odbc_database '+$DatabasePrefix+'_RanShop'),
        'shop_odbc_pool_size 1','shop_odbc_response_time 5'
    )
    [IO.File]::WriteAllLines((Join-Path $output ($role.Name+'.cfg')),$lines,[Text.Encoding]::ASCII)
    Write-Output ($role.Name+'.cfg template written; no encrypted config or machine binding was generated.')
}
Write-Output 'Next: run Open-ServerSetting.ps1 on the destination server. No SQL connection or server process was started.'