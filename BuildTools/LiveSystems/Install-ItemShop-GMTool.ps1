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
    if($name -notmatch '^[A-Za-z0-9_]{1,128}$'){throw 'Use a plain SQL database name (letters, digits and underscore).'}
}
$manifest=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'SQL-FILES.json') -Raw -Encoding UTF8|ConvertFrom-Json
$scripts=@('Install-LiveShop.sql','Install-GMShopAdmin.sql')
foreach($script in $scripts){
    $expected=@($manifest|Where-Object {$_.file -ceq $script})
    if($expected.Count -ne 1 -or $expected[0].sha256 -notmatch '^[0-9a-fA-F]{64}$' -or
        (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $script) -Algorithm SHA256).Hash -ine $expected[0].sha256){throw ('SQL script verification failed: '+$script)}
}
if(!$PSCmdlet.ShouldProcess(($ServerInstance+' / '+$ShopDatabase),'Install ItemShop and GMTool schema/procedures')){return}
$builder=[Data.SqlClient.SqlConnectionStringBuilder]::new()
$builder['Data Source']=$ServerInstance;$builder['Initial Catalog']='master';$builder['Connect Timeout']=10
$connection=$null;$secure=$null
try{
    if($UseSqlLogin){
        $credential=Get-Credential -Message 'SQL Server login (credentials remain in memory)'
        if(!$credential){throw 'SQL login was not supplied'}
        $secure=$credential.Password.Copy();$secure.MakeReadOnly()
        $sqlCredential=[Data.SqlClient.SqlCredential]::new($credential.UserName,$secure)
        $connection=[Data.SqlClient.SqlConnection]::new($builder.ConnectionString,$sqlCredential)
    }else{
        $builder['Integrated Security']=$true
        $connection=[Data.SqlClient.SqlConnection]::new($builder.ConnectionString)
    }
    $connection.Open()
    foreach($name in @($ShopDatabase,$UserDatabase,$GameDatabase)){
        $check=$connection.CreateCommand();$check.CommandText='SELECT DB_ID(@Name)'
        [void]$check.Parameters.Add('@Name',[Data.SqlDbType]::NVarChar,128);$check.Parameters['@Name'].Value=$name
        if($check.ExecuteScalar() -is [DBNull]){throw ('Required database does not exist: '+$name)}
    }
    foreach($script in $scripts){
        $sql=[IO.File]::ReadAllText((Join-Path $PSScriptRoot $script)).Replace('$'+'(ShopDatabase)',$ShopDatabase).Replace('$'+'(UserDatabase)',$UserDatabase).Replace('$'+'(GameDatabase)',$GameDatabase)
        if($sql -match '\$\([^)]+\)'){throw 'Unresolved SQLCMD variable'}
        $number=0
        foreach($batch in [regex]::Split($sql,'(?m)^\s*GO\s*(?:--[^\r\n]*)?\r?$')){
            if(!$batch.Trim().Length){continue};$number++
            $command=$connection.CreateCommand();$command.CommandTimeout=60;$command.CommandText=$batch
            try{[void]$command.ExecuteNonQuery()}catch{throw ('SQL update stopped in '+$script+' batch '+$number+': '+$_.Exception.Message)}
        }
        Write-Output ('Installed: '+$script)
    }
    Write-Output 'ItemShop / GMTool SQL update complete. Start the matching x64 programs.'
}finally{
    if($connection){$connection.Dispose()}
    if($secure){$secure.Dispose()}
}
