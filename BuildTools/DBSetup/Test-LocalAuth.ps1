$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Data
$credential=Get-Content -LiteralPath 'D:\Juver2010\jv2026-x64\dev-credentials.json' -Raw | ConvertFrom-Json
$c=New-Object System.Data.SqlClient.SqlConnection('Server=.\SQLEXPRESS;Database=Juver2026X64_RanUser;Integrated Security=True;Encrypt=False;Application Name=Juver2026X64AuthCheck')
$c.Open()
try {
    function Verify-NormalLogin([string]$password,[int]$expected) {
        $transaction=$c.BeginTransaction()
        try {
            $cmd=$c.CreateCommand(); $cmd.Transaction=$transaction
            $cmd.CommandType=[Data.CommandType]::StoredProcedure; $cmd.CommandText='dbo.user_verify'
            $strings=@{'@userId'=$credential.username;'@userPass'=$password;'@userIp'='127.0.0.1';'@proPass'='';'@proNum'='';'@pcID_HWID'='Juver2026X64NativeTest';'@pcID_MAC'='Juver2026X64NativeTest'}
            foreach($key in $strings.Keys){[void]$cmd.Parameters.Add($key,[Data.SqlDbType]::VarChar,65);$cmd.Parameters[$key].Value=$strings[$key]}
            $numbers=@{'@SvrGrpNum'=1;'@SvrNum'=0;'@bPCIDSingleLogin'=1;'@bPCIDCheckLogin'=1}
            foreach($key in $numbers.Keys){[void]$cmd.Parameters.Add($key,[Data.SqlDbType]::Int);$cmd.Parameters[$key].Value=$numbers[$key]}
            $result=$cmd.Parameters.Add('@nReturn',[Data.SqlDbType]::Int);$result.Direction=[Data.ParameterDirection]::Output
            [void]$cmd.ExecuteNonQuery()
            if([int]$result.Value -ne $expected){throw ('Unexpected authentication result: '+$result.Value)}
            if($expected -eq 3){
                $state=$c.CreateCommand();$state.Transaction=$transaction;$state.CommandText="SELECT UserLoginState FROM dbo.UserInfo WHERE UserID='x64test'"
                if([int]$state.ExecuteScalar() -ne 1){throw 'Successful login did not set online state'}
                $state.Dispose()
            }
            $cmd.Dispose()
        } finally {$transaction.Rollback();$transaction.Dispose()}
    }
    Verify-NormalLogin ([Guid]::NewGuid().ToString('N').Substring(0,18)) 0
    Write-Output 'PASS genuine user_verify rejects an incorrect password.'
    Verify-NormalLogin $credential.password 3
    Write-Output 'PASS genuine user_verify accepts the private local credential (normal player); state/log writes rolled back.'
    $check=$c.CreateCommand();$check.CommandText="SELECT UserType,UserLoginState FROM dbo.UserInfo WHERE UserID='x64test'";$reader=$check.ExecuteReader()
    if(!$reader.Read() -or $reader.GetInt32(0) -ne 0 -or $reader.GetInt32(1) -ne 0){throw 'Unexpected post-test account state'}
    $reader.Close();$check.Dispose()
    Write-Output 'PASS account remains common type 0 and offline.'
} finally {$c.Dispose();$credential=$null}