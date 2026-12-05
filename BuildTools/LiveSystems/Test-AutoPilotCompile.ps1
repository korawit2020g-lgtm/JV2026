$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$source='D:\Juver2010\Source'
$release=Join-Path $source '_Build\x64\Release'
$job=Join-Path $source ('_Build\x64\AutoPilotCompile-'+[Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $job -Force)
$tools='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64'
$dev='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat'
$units=@(
    @{ Project='Lib_ClientUI'; Path='Interface\AutoPilotWindow.cpp'; Name='AutoPilotWindow' },
    @{ Project='Lib_ClientUI'; Path='Interface\LiveSystemsBar.cpp'; Name='LiveSystemsBar' },
    @{ Project='Lib_Client'; Path='G-Logic\GLAutoPilotC.cpp'; Name='GLAutoPilotC' }
)
$steps=@('@echo off',('call "'+$dev+'" -no_logo -arch=x64 -host_arch=x64'),'if errorlevel 1 exit /b %errorlevel%')
$sourceHashes=@()
foreach($unit in $units){
    $root=Join-Path $source $unit.Project
    $file=Join-Path $root $unit.Path
    $sourceHashes+=@{Path=$file;Hash=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash}
    $rows=@(Get-Content (Join-Path $release ($unit.Project+'\'+$unit.Project+'.tlog\CL.command.1.tlog')))
    $commands=@(for($i=0;$i -lt $rows.Count-1;$i++){if($rows[$i].Equals('^'+$file,[StringComparison]::OrdinalIgnoreCase)){$rows[$i+1]}})
    if($commands.Count -ne 1){throw ('Compile command missing or ambiguous: '+$file)}
    $cmd=$commands[0]
    $cmd=[regex]::Replace($cmd,'(?i)/Yu"[^"]+"','/Y-')
    $cmd=[regex]::Replace($cmd,'(?i)/Fp"[^"]+"','')
    $cmd=[regex]::Replace($cmd,'(?i)/Fo"[^"]+"',('/Fo"'+(Join-Path $job ($unit.Name+'.obj'))+'"'))
    $cmd=[regex]::Replace($cmd,'(?i)/Fd"[^"]+"',('/Fd"'+(Join-Path $job ($unit.Name+'.pdb'))+'"'))
    if($cmd -notmatch '/Y-' -or $cmd -notmatch [regex]::Escape('/Fo"'+$job) -or $cmd -notmatch [regex]::Escape('/Fd"'+$job)){throw 'Unsafe compiler output path'}
    $rsp=Join-Path $job ($unit.Name+'.rsp')
    [IO.File]::WriteAllText($rsp,$cmd,[Text.UTF8Encoding]::new($false))
    $steps+=('cd /d "'+$root+'"')
    $steps+=('"'+(Join-Path $tools 'cl.exe')+'" @"'+$rsp+'"')
    $steps+='if errorlevel 1 exit /b %errorlevel%'
}
$steps+='exit /b 0'
$batch=Join-Path $job 'compile.cmd'
[IO.File]::WriteAllText($batch,($steps -join "`r`n"),[Text.UTF8Encoding]::new($false))
& $env:ComSpec /d /c $batch *> (Join-Path $job 'compile.log')
if($LASTEXITCODE -ne 0){throw ('Compile failed, see '+(Join-Path $job 'compile.log'))}
foreach($item in $sourceHashes){if((Get-FileHash -LiteralPath $item.Path -Algorithm SHA256).Hash -ne $item.Hash){throw 'Source changed during compile'}}
[PSCustomObject]@{Result='PASS';Job=$job;Sources=$sourceHashes}|ConvertTo-Json -Depth 4
