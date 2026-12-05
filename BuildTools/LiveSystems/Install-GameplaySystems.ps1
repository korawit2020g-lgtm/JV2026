#Requires -Version 5.1
[CmdletBinding(SupportsShouldProcess=$true)]
param(
 [Parameter(Mandatory=$true)][string]$ServerInstance,
 [string]$ShopDatabase='RanShop',
 [string]$UserDatabase='RanUser',
 [string]$GameDatabase='RanGame1',
 [switch]$UseSqlLogin
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
foreach($name in @($ShopDatabase,$UserDatabase,$GameDatabase)){
 if($name -notmatch '^[A-Za-z0-9_]{1,128}$'){throw 'Use a plain SQL database name.'}
}
$scripts=@('Install-LegacyShopAdapter.sql','Install-LiveShop.sql','Install-GMShopAdmin.sql','Install-Dungeons.sql','Install-LiveShopPresence.sql','Install-GiftDelivery.sql','Install-LiveShopGifts.sql')
function ReadHash([string]$Path){
 $stream=[IO.File]::OpenRead($Path);$sha=[Security.Cryptography.SHA256]::Create()
 try{return ([BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-','').ToLowerInvariant()}finally{$sha.Dispose();$stream.Dispose()}
}
$manifest=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'SQL-FILES.json') -Raw -Encoding UTF8|ConvertFrom-Json
foreach($file in $scripts){
 $entry=@($manifest|Where-Object {$_.file -ceq $file})
 if($entry.Count -ne 1 -or $entry[0].sha256 -notmatch '^[0-9a-fA-F]{64}$' -or
  (ReadHash (Join-Path $PSScriptRoot $file)) -ine $entry[0].sha256){throw ('SQL file verification failed: '+$file)}
}
if(!$PSCmdlet.ShouldProcess(($ServerInstance+' / '+$GameDatabase+' + '+$ShopDatabase),'Install matching x64 dungeon and gift procedures (stop game services first)')){return}
$builder=[Data.SqlClient.SqlConnectionStringBuilder]::new()
$builder['Data Source']=$ServerInstance;$builder['Initial Catalog']='master';$builder['Connect Timeout']=10
$connection=$null;$secure=$null
try{
 if($UseSqlLogin){
  $credential=Get-Credential -Message 'SQL Server login (not written to disk)'
  if(!$credential){throw 'SQL login not supplied'}
  $secure=$credential.Password.Copy();$secure.MakeReadOnly()
  $sqlCredential=[Data.SqlClient.SqlCredential]::new($credential.UserName,$secure)
  $connection=[Data.SqlClient.SqlConnection]::new($builder.ConnectionString,$sqlCredential)
 }else{
  $builder['Integrated Security']=$true
  $connection=[Data.SqlClient.SqlConnection]::new($builder.ConnectionString)
 }
 $connection.add_InfoMessage({param($sender,$eventArgs) Write-Host $eventArgs.Message})
 $connection.Open()
 $identityCommand=$connection.CreateCommand()
 $identityCommand.CommandText="SELECT CONVERT(nvarchar(128),SERVERPROPERTY('ServerName'))+N' | instance='+COALESCE(CONVERT(nvarchar(128),SERVERPROPERTY('InstanceName')),N'(default)')"
 try{Write-Host ('Connected SQL: '+$identityCommand.ExecuteScalar())}finally{$identityCommand.Dispose()}
 foreach($name in @($ShopDatabase,$UserDatabase,$GameDatabase)){
  $cmd=$connection.CreateCommand();$cmd.CommandText='SELECT DB_ID(@Name)'
  [void]$cmd.Parameters.Add('@Name',[Data.SqlDbType]::NVarChar,128);$cmd.Parameters['@Name'].Value=$name
  try{if($cmd.ExecuteScalar() -is [DBNull]){throw ('Database missing: '+$name)}}finally{$cmd.Dispose()}
 }
 foreach($file in $scripts){
  $sql=[IO.File]::ReadAllText((Join-Path $PSScriptRoot $file)).Replace('$'+'(ShopDatabase)',$ShopDatabase).Replace('$'+'(UserDatabase)',$UserDatabase).Replace('$'+'(GameDatabase)',$GameDatabase)
  if($sql -match '\$\([^)]+\)'){throw 'Unresolved SQLCMD variable'}
  $number=0
  foreach($batch in [regex]::Split($sql,'(?m)^\s*GO\s*(?:--[^\r\n]*)?\r?$')){
   if(!$batch.Trim().Length){continue};$number++
   $command=$connection.CreateCommand();$command.CommandTimeout=60;$command.CommandText=$batch
   try{[void]$command.ExecuteNonQuery()}catch{throw ('SQL update stopped at '+$file+' batch '+$number+': '+$_.Exception.Message)}finally{$command.Dispose()}
  }
  Write-Output ('Installed: '+$file)
 }
 Write-Output 'Dungeon / gifts / GMTool SQL complete. Start all matching x64 server programs.'
}finally{
 if($connection){$connection.Dispose()}
 if($secure){$secure.Dispose()}
}
