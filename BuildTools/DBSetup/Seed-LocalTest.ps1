$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Data
$state = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'setup-state.json') -Raw | ConvertFrom-Json
$connection = New-Object System.Data.SqlClient.SqlConnection('Server=.\SQLEXPRESS;Database=Juver2026X64_RanUser;Integrated Security=True;Encrypt=False;Connect Timeout=10;Application Name=Juver2026X64LocalTest')
$connection.Open()
function Command($text) {
    $command = $connection.CreateCommand()
    $command.CommandText = $text
    return $command
}
try {
    $check = Command "SELECT CAST(value AS nvarchar(128)) FROM sys.extended_properties WHERE class=0 AND name=N'Juver2026X64_SetupId'"
    if ($check.ExecuteScalar() -ne $state.SetupId) { throw 'The database does not belong to this isolated setup.' }
    $check.Dispose()
    $topology = Command @'
IF EXISTS(SELECT * FROM dbo.ServerGroup WHERE SGNum=1 AND
    (OdbcName<>'Juver2026X64_RanGame' OR OdbcLogName<>'Juver2026X64_RanLog'))
    RAISERROR('Existing server group 1 differs; refusing to overwrite it.',16,1)
ELSE IF NOT EXISTS(SELECT * FROM dbo.ServerGroup WHERE SGNum=1)
    INSERT dbo.ServerGroup(SGNum,SGName,OdbcName,OdbcUserID,OdbcPassword,OdbcLogName,OdbcLogUserID,OdbcLogPassword)
    VALUES(1,'Juver2026 x64 Local','Juver2026X64_RanGame','','','Juver2026X64_RanLog','','');
IF EXISTS(SELECT * FROM dbo.ServerInfo WHERE SGNum=1 AND SvrNum=0 AND SvrType<>4)
    RAISERROR('Existing server 0 has a different role; refusing to overwrite it.',16,1)
ELSE IF NOT EXISTS(SELECT * FROM dbo.ServerInfo WHERE SGNum=1 AND SvrNum=0)
    INSERT dbo.ServerInfo(SGNum,SvrNum,SvrType) VALUES(1,0,4);
'@
    [void]$topology.ExecuteNonQuery()
    $topology.Dispose()
    $credentialPath = 'D:\Juver2010\jv2026-x64\dev-credentials.json'
    $check = Command 'SELECT COUNT(*) FROM dbo.UserInfo WHERE UserID=@user'
    [void]$check.Parameters.Add('@user',[Data.SqlDbType]::VarChar,25)
    $check.Parameters['@user'].Value = 'x64test'
    $exists = [int]$check.ExecuteScalar()
    $check.Dispose()
    if ($exists) {
        Write-Output 'Existing x64test account left unchanged.'
        if (!(Test-Path -LiteralPath $credentialPath)) { throw 'Existing account has no local credential receipt; no password was reset.' }
    } else {
        $random = [Security.Cryptography.RandomNumberGenerator]::Create()
        function New-Secret {
            $bytes = New-Object byte[] 18
            $random.GetBytes($bytes)
            $alphabet = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'
            return -join ($bytes | ForEach-Object { $alphabet[$_ % $alphabet.Length] })
        }
        $password = New-Secret
        $secondary = New-Secret
        $answer = New-Secret
        $register = Command 'dbo.user_register'
        $register.CommandType = [Data.CommandType]::StoredProcedure
        $strings = @{
            '@userId'='x64test'; '@userPass1'=$password; '@userPass2'=$secondary; '@userSA'=$answer
            '@userMail'='x64test@example.invalid'; '@userFullName'='Local x64 test player'; '@pcID_HWID'=''; '@pcID_MAC'=''
        }
        foreach ($name in $strings.Keys) {
            [void]$register.Parameters.Add($name,[Data.SqlDbType]::VarChar,65)
            $register.Parameters[$name].Value = $strings[$name]
        }
        $numbers = @{'@SvrGrpNum'=1;'@SvrNum'=0;'@bRegisterPCIDCheck'=1;'@bRegisterEmailCheck'=1;'@emRegisterUseReferral'=0;'@dwreferralUserNum'=0}
        foreach ($name in $numbers.Keys) {
            [void]$register.Parameters.Add($name,[Data.SqlDbType]::Int)
            $register.Parameters[$name].Value = $numbers[$name]
        }
        $result = $register.Parameters.Add('@nReturn',[Data.SqlDbType]::Int)
        $result.Direction = [Data.ParameterDirection]::Output
        [void]$register.ExecuteNonQuery()
        if ([int]$result.Value -ne 0) { throw ('The genuine user_register procedure returned '+$result.Value) }
        $register.Dispose()
        # The supplied registration default is PREMIUM=1; the source enum's
        # least-privileged ordinary player is USER_TYPE_COMMON=0.
        $ordinary = Command "UPDATE dbo.UserInfo SET UserType=0 WHERE UserID='x64test' AND UserType=1"
        [void]$ordinary.ExecuteNonQuery()
        $ordinary.Dispose()
        $random.Dispose()
        $receipt = [ordered]@{
            username='x64test'; password=$password; secondaryPassword=$secondary; securityAnswer=$answer
            profile='SP_MINCOMS; use_login_control=true; use_login_control_md5=false'
            privilege='Ordinary player, generated using the provided user_register procedure'
            database='Juver2026X64_RanUser'
        }
        [IO.File]::WriteAllText($credentialPath,($receipt|ConvertTo-Json),[Text.UTF8Encoding]::new($false))
        $acl = New-Object Security.AccessControl.FileSecurity
        $acl.SetAccessRuleProtection($true,$false)
        $identity = [Security.Principal.WindowsIdentity]::GetCurrent().User
        $acl.SetOwner($identity)
        $acl.AddAccessRule((New-Object Security.AccessControl.FileSystemAccessRule($identity,'FullControl','Allow')))
        $acl.AddAccessRule((New-Object Security.AccessControl.FileSystemAccessRule('SYSTEM','FullControl','Allow')))
        Set-Acl -LiteralPath $credentialPath -AclObject $acl
        Write-Output "Created ordinary x64test using genuine registration. Credentials saved only to $credentialPath"
    }
    $verify = Command "SELECT UserNum,UserType,UserAvailable,UserLoginState,SGNum,SvrNum FROM dbo.UserInfo WHERE UserID='x64test'"
    $reader = $verify.ExecuteReader()
    while($reader.Read()) {
        Write-Output ("Account metadata: id={0}; type={1}; available={2}; online={3}; group={4}; server={5}" -f $reader.GetValue(0),$reader.GetValue(1),$reader.GetValue(2),$reader.GetValue(3),$reader.GetValue(4),$reader.GetValue(5))
        if ([int]$reader.GetValue(1) -ne 0 -or [int]$reader.GetValue(2) -ne 1) { throw 'Unexpected account privileges or availability.' }
    }
    $reader.Close()
    $verify.Dispose()
} finally { $connection.Dispose() }
