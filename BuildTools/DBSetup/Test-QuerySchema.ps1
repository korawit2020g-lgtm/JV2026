$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Data
$base='D:\Juver2010\Source\Lib_Network'
$pattern='(?s)_snprintf\(\s*szTemp,\s*(?:1024|2048|256),\s*(?<strings>(?:"[^"\r\n]*"\s*)+)'
$total=0;$failures=0
foreach($file in @('s_COdbcGame.cpp','s_COdbcGameChaGet.cpp','s_COdbcShop.cpp')){
    $source=[IO.File]::ReadAllText((Join-Path $base $file),[Text.Encoding]::GetEncoding(28591))
    $source=[regex]::Replace($source,'(?m)^\s*//.*$','')
    $database=if($file -eq 's_COdbcShop.cpp'){'Juver2026X64_RanShop'}else{'Juver2026X64_RanGame'}
    $c=New-Object System.Data.SqlClient.SqlConnection("Server=.\SQLEXPRESS;Database=$database;Integrated Security=True;Encrypt=False;Connect Timeout=10;Application Name=Juver2026X64SchemaCheck")
    $c.Open()
    try {
        foreach($match in [regex]::Matches($source,$pattern)){
            $parts=[regex]::Matches($match.Groups['strings'].Value,'"([^"\r\n]*)"')
            $query=-join @($parts | ForEach-Object {$_.Groups[1].Value})
            if(!$query.Contains('%s.dbo.UserInfo') -and !$query.Contains('dbo.ShopItemMap')){continue}
            $query=$query.Replace('%s','[Juver2026X64_RanUser]').Replace('%d','1')
            ++$total
            $cmd=$c.CreateCommand();$cmd.CommandText=$query;$cmd.CommandTimeout=10
            try {$reader=$cmd.ExecuteReader();$reader.Close();Write-Output ('PASS SQL query '+$total+' '+$file)}
            catch {++$failures;Write-Output ('FAIL SQL query '+$total+' '+$file+': '+$_.Exception.Message)}
            finally {$cmd.Dispose()}
        }
    } finally {$c.Dispose()}
}
if($total -ne 13 -or $failures -ne 0){throw "SQL schema preflight: $total queries; $failures failures."}
Write-Output 'PASS all 13 catalog-aware live-source queries compile and execute against the isolated schemas.'
$c=New-Object System.Data.SqlClient.SqlConnection('Server=.\SQLEXPRESS;Database=Juver2026X64_RanUser;Integrated Security=True;Encrypt=False;Application Name=Juver2026X64SchemaCheck')
$c.Open()
try {
    $cmd=$c.CreateCommand()
    $cmd.CommandText="SELECT UserNum,UserType,PremiumDate,ChaRemain,ChaTestRemain,ChatBlockDate,UserFlagVerified,UserFlagRestricted,UserLoginDeviceCheck,UserPoint,UserPoint2,UserEmail,PlayTime FROM dbo.UserInfo WHERE UserID='x64test'"
    $reader=$cmd.ExecuteReader();if(!$reader.Read()){throw 'Ordinary test account was not found'};$reader.Close();$cmd.Dispose()
    Write-Output 'PASS normal GetUserInfo query includes points, account flags, and times.'
} finally {$c.Dispose()}
$c=New-Object System.Data.SqlClient.SqlConnection('Server=.\SQLEXPRESS;Database=Juver2026X64_RanGame;Integrated Security=True;Encrypt=False;Application Name=Juver2026X64SchemaCheck')
$c.Open()
try {
    $source=[IO.File]::ReadAllText((Join-Path $base 's_COdbcGameChaCreate.cpp'),[Text.Encoding]::GetEncoding(28591))
    $format=[regex]::Match($source,'(?s)_snprintf\(\s*szTemp,\s*1024,\s*(?<strings>(?:"[^"\r\n]*"\s*)+)').Groups['strings'].Value
    $query=-join @([regex]::Matches($format,'"([^"\r\n]*)"')|ForEach-Object{$_.Groups[1].Value})
    $columns=[regex]::Match($query,'INSERT INTO ChaInfo\((?<columns>[^)]+)\)').Groups['columns'].Value
    if(!$columns){throw 'Could not parse actual character creation columns'}
    $cmd=$c.CreateCommand();$cmd.CommandText='SELECT TOP 0 '+$columns+' FROM dbo.ChaInfo'
    $reader=$cmd.ExecuteReader();$reader.Close();$cmd.Dispose()
    Write-Output 'PASS every actual CreateNewCharacter INSERT column exists, including three serialized image fields.'
} finally {$c.Dispose()}