$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Data
$state=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'setup-state.json') -Raw | ConvertFrom-Json
# The supplied base dumps predate fields referenced by the current C++ source.
# These additive migrations belong only to this setup's isolated test databases.
$changes=@{
    Juver2026X64_RanUser=@(
        ,@('UserInfo','UserPoint2','int NOT NULL CONSTRAINT DF_X64_UserPoint2 DEFAULT(0)')
    )
    Juver2026X64_RanGame=@(
        @('ChaInfo','ChaResu','bigint NOT NULL CONSTRAINT DF_X64_ChaResu DEFAULT(0)'),
        @('ChaInfo','ChaMMR','bigint NOT NULL CONSTRAINT DF_X64_ChaMMR DEFAULT(0)'),
        @('ChaInfo','ChaPromisePoint','int NOT NULL CONSTRAINT DF_X64_ChaPromisePoint DEFAULT(0)'),
        @('ChaInfo','ChaPlatinumUse','int NOT NULL CONSTRAINT DF_X64_ChaPlatinumUse DEFAULT(0)'),
        @('ChaInfo','ChaPlatinumExpiryTime',"datetime NOT NULL CONSTRAINT DF_X64_ChaPlatinumExpiryTime DEFAULT('19700101')"),
        @('ChaInfo','ChaPlatinumAttack','int NOT NULL CONSTRAINT DF_X64_ChaPlatinumAttack DEFAULT(0)'),
        @('ChaInfo','ChaPlatinumDefense','int NOT NULL CONSTRAINT DF_X64_ChaPlatinumDefense DEFAULT(0)'),
        @('ChaInfo','ChaPlatinumMelee','int NOT NULL CONSTRAINT DF_X64_ChaPlatinumMelee DEFAULT(0)'),
        @('ChaInfo','ChaPlatinumShooting','int NOT NULL CONSTRAINT DF_X64_ChaPlatinumShooting DEFAULT(0)'),
        @('ChaInfo','ChaPlatinumEnergy','int NOT NULL CONSTRAINT DF_X64_ChaPlatinumEnergy DEFAULT(0)'),
        @('ChaInfo','ChaPlatinumHitRate','int NOT NULL CONSTRAINT DF_X64_ChaPlatinumHitRate DEFAULT(0)'),
        @('ChaInfo','ChaPlatinumAvoid','int NOT NULL CONSTRAINT DF_X64_ChaPlatinumAvoid DEFAULT(0)'),
        @('ChaInfo','ChaDailyLogin','image NULL'),
        @('ChaInfo','ChaCodex','image NULL'),
        @('ChaInfo','ChaBattlePass','image NULL'),
        @('ChaInfo','ChaDailyLoginStreak','bigint NOT NULL CONSTRAINT DF_X64_ChaDailyLoginStreak DEFAULT(0)'),
        @('ChaInfo','ChaBattlePassLevel','bigint NOT NULL CONSTRAINT DF_X64_ChaBattlePassLevel DEFAULT(0)'),
        @('ChaInfo','ChaBattlePassEXP','bigint NOT NULL CONSTRAINT DF_X64_ChaBattlePassEXP DEFAULT(0)'),
        @('ChaInfo','ChaBattlePassPremium','int NOT NULL CONSTRAINT DF_X64_ChaBattlePassPremium DEFAULT(0)')
    )
    Juver2026X64_RanShop=@(
        @('ShopItemMap','ItemOrder','int NOT NULL CONSTRAINT DF_X64_ItemOrder DEFAULT(0)'),
        @('ShopItemMap','ItemVisible','int NOT NULL CONSTRAINT DF_X64_ItemVisible DEFAULT(0)')
    )
}
$encoding=New-Object Text.UTF8Encoding($false)
foreach($database in $changes.Keys){
    $c=New-Object System.Data.SqlClient.SqlConnection("Server=.\SQLEXPRESS;Database=$database;Integrated Security=True;Encrypt=False;Application Name=Juver2026X64SourceSchema")
    $c.Open()
    try {
        $check=$c.CreateCommand();$check.CommandText="SELECT CAST(value AS nvarchar(128)) FROM sys.extended_properties WHERE class=0 AND name=N'Juver2026X64_SetupId'"
        if($check.ExecuteScalar() -ne $state.SetupId){throw "Database $database does not belong to this setup."};$check.Dispose()
        $sql=New-Object Text.StringBuilder
        foreach($change in $changes[$database]){
            [void]$sql.AppendLine("IF COL_LENGTH(N'dbo.$($change[0])',N'$($change[1])') IS NULL")
            [void]$sql.AppendLine("    ALTER TABLE dbo.[$($change[0])] ADD [$($change[1])] $($change[2]);")
        }
        [IO.File]::WriteAllText((Join-Path $PSScriptRoot "$database.runtime-columns.sql"),$sql.ToString(),$encoding)
        $transaction=$c.BeginTransaction()
        try {$cmd=$c.CreateCommand();$cmd.Transaction=$transaction;$cmd.CommandText=$sql.ToString();[void]$cmd.ExecuteNonQuery();$cmd.Dispose();$transaction.Commit()}
        catch {$transaction.Rollback();throw}
        finally {$transaction.Dispose()}
        $line="Applied source-contract column migration to $database (add missing only; no rows reset)."
        [IO.File]::AppendAllText((Join-Path $PSScriptRoot 'runtime-columns.log'),[DateTime]::Now.ToString('o')+' '+$line+[Environment]::NewLine,$encoding)
        Write-Output $line
    } finally {$c.Dispose()}
}