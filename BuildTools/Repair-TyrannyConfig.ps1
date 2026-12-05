# Repairs only the proven seven-field Tyranny schedule variant, using the native
# codec. Preview is the default. Never launches a game/server or contacts SQL.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateNotNullOrEmpty()][string]$GameRoot,
    [string]$CodecPath,
    [ValidateRange(1,10080)][int]$ExpectedRows=35,
    [switch]$Apply
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2.0
$GameRoot=(Resolve-Path -LiteralPath $GameRoot).ProviderPath
if(!(Test-Path -LiteralPath $GameRoot -PathType Container)){throw 'GameRoot must be an existing game directory.'}
if(!$CodecPath){
    $CodecPath=Join-Path $PSScriptRoot 'RuntimeParamCodec.exe'
    if(!(Test-Path -LiteralPath $CodecPath -PathType Leaf)){
        $CodecPath=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\Packages\Juver2026-x64\Client\Tools\RuntimeParamCodec.exe'))
    }
}
$CodecPath=(Resolve-Path -LiteralPath $CodecPath).ProviderPath
if(!(Test-Path -LiteralPath $CodecPath -PathType Leaf)){throw 'Supply the genuine x64 RuntimeParamCodec.exe with -CodecPath.'}
$configDirectory=Join-Path $GameRoot 'Data\GLogicServer'
$config=Join-Path $configDirectory '_event_tyranny.ini'
if(!(Test-Path -LiteralPath $config -PathType Leaf)){throw 'Missing Data\GLogicServer\_event_tyranny.ini.'}
$originalHash=(Get-FileHash -LiteralPath $config -Algorithm SHA256).Hash
$encoding=[Text.Encoding]::GetEncoding(28591)
$tempBase=[IO.Path]::GetFullPath([IO.Path]::GetTempPath())
$work=Join-Path $tempBase ('JuverTyrannyRepair-'+[Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $work)
$staged=$null
function Invoke-NativeCodec([string]$mode,[string]$inputFile,[string]$outputFile){
    $codecOutput=@(& $CodecPath $mode $inputFile $outputFile)
    if($LASTEXITCODE -ne 0){throw ('Native codec failed during '+$mode+'. Original config has not been replaced by this step.')} 
    foreach($message in $codecOutput){Write-Verbose $message}
}
function Check-Schedule([string[]]$fields,[int]$row){
    if($fields.Count -ne 6){throw ('Expected six schedule fields at row '+$row)}
    foreach($index in @(0,1,2,4,5)){
        if($fields[$index] -notmatch '^[0-9]+$' -or $fields[$index].Length -gt 5){throw ('Invalid numeric schedule field at row '+$row)}
    }
    if([int]$fields[0] -lt 1 -or [int]$fields[0] -gt 7 -or [int]$fields[1] -gt 23 -or [int]$fields[2] -gt 59 -or [int]$fields[4] -gt 1 -or [int]$fields[5] -gt 1){throw ('Invalid schedule range at row '+$row)}
    if(!$fields[3] -or ![string]::Equals([IO.Path]::GetFileName($fields[3]),$fields[3],[StringComparison]::Ordinal)){throw ('Expected a buff filename at row '+$row)}
    if(!(Test-Path -LiteralPath (Join-Path $configDirectory $fields[3]) -PathType Leaf)){throw ('Referenced buff file is missing at schedule row '+$row)}
}
try{
    $plain=Join-Path $work 'original.private.ini'
    Invoke-NativeCodec decode $config $plain
    $output=New-Object 'System.Collections.Generic.List[string]'
    $row=0;$extraCount=0;$buffFixes=0
    foreach($line in [IO.File]::ReadAllLines($plain,$encoding)){
        $match=[regex]::Match($line,'^(?<prefix>[ \t]*BATTLE_TIME[ \t]*=[ \t]*)(?<values>[^\r\n]*)$',[Text.RegularExpressions.RegexOptions]::CultureInvariant)
        if(!$match.Success){$output.Add($line);continue}
        $row++
        $fields=@($match.Groups['values'].Value.Split(',') | ForEach-Object{$_.Trim()})
        if($fields.Count -ne 6 -and $fields.Count -ne 7){throw ('Unsupported schedule field count at row '+$row)}
        if($fields.Count -eq 7){
            if(![string]::Equals($fields[6],'1',[StringComparison]::Ordinal)){throw ('Unknown seventh-field variant at row '+$row+'; no migration was applied.')}
            $output.Add('; legacy_extra_field='+$fields[6]+' (preserved from BATTLE_TIME row '+$row+'; no runtime meaning assigned)')
            $fields=@($fields[0..5]);$extraCount++
        }
        if([string]::Equals($fields[3],'_tyranny_buff01..ini',[StringComparison]::Ordinal)){
            if(Test-Path -LiteralPath (Join-Path $configDirectory $fields[3])){throw 'Double-dot buff file exists; automatic typo repair is ambiguous.'}
            $replacement='_tyranny_buff01.ini'
            if(!(Test-Path -LiteralPath (Join-Path $configDirectory $replacement) -PathType Leaf)){throw 'Single-dot buff file is absent; no typo repair was applied.'}
            $fields[3]=$replacement;$buffFixes++
        }
        Check-Schedule $fields $row
        $output.Add($match.Groups['prefix'].Value+($fields -join ','))
    }
    if($row -ne $ExpectedRows){throw ('Expected '+$ExpectedRows+' schedules but found '+$row+'. Review this different config before applying.')}
    $candidatePlain=Join-Path $work 'candidate.private.ini'
    [IO.File]::WriteAllLines($candidatePlain,$output,$encoding)
    $candidateCipher=Join-Path $work 'candidate.encrypted.ini'
    Invoke-NativeCodec encode $candidatePlain $candidateCipher
    $roundtrip=Join-Path $work 'roundtrip.private.ini'
    Invoke-NativeCodec decode $candidateCipher $roundtrip
    $expected=[IO.File]::ReadAllText($candidatePlain,$encoding).TrimEnd([char[]]"`r`n")
    $actual=[IO.File]::ReadAllText($roundtrip,$encoding).TrimEnd([char[]]"`r`n")
    if(![string]::Equals($actual,$expected,[StringComparison]::Ordinal)){throw 'Encrypted native round-trip mismatch; no config was replaced.'}
    $checkedRows=0
    foreach($line in [IO.File]::ReadAllLines($roundtrip,$encoding)){
        $match=[regex]::Match($line,'^[ \t]*BATTLE_TIME[ \t]*=[ \t]*(?<values>[^\r\n]*)$',[Text.RegularExpressions.RegexOptions]::CultureInvariant)
        if($match.Success){$checkedRows++;Check-Schedule @($match.Groups['values'].Value.Split(',')|ForEach-Object{$_.Trim()}) $checkedRows}
    }
    if($checkedRows -ne $ExpectedRows){throw 'Round-trip schedule count mismatch.'}
    $header=[IO.File]::ReadAllBytes($candidateCipher)
    $outputVersion=if($header.Length -ge 4){[BitConverter]::ToInt32($header,0)}else{0}; if($header.Length -lt 20 -or $outputVersion -notin @(9,11)){throw 'Expected a supported native version9/11 writer.'}
    $backup=$null
    $mode='PREVIEW'
    if($Apply -and ($extraCount -gt 0 -or $buffFixes -gt 0)){
        if((Get-FileHash -LiteralPath $config -Algorithm SHA256).Hash -ne $originalHash){throw 'Original config changed during preparation; no replacement was attempted.'}
        $stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss',[Globalization.CultureInfo]::InvariantCulture)+'-'+[Guid]::NewGuid().ToString('N')
        $backupDirectory=Join-Path $GameRoot ('OperatorBackups\TyrannyConfig\'+$stamp)
        [void](New-Item -ItemType Directory -Path $backupDirectory)
        $backup=Join-Path $backupDirectory '_event_tyranny.ini'
        [IO.File]::Copy($config,$backup,$false)
        if((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ne $originalHash){throw 'Encrypted original backup verification failed.'}
        $staged=Join-Path $configDirectory ('_event_tyranny.ini.'+[Guid]::NewGuid().ToString('N')+'.tmp')
        [IO.File]::Copy($candidateCipher,$staged,$false)
        # File.Replace is atomic on supported Windows filesystems. Never fall
        # back to deleting/truncating the existing config if replacement fails.
        [IO.File]::Replace($staged,$config,[System.Management.Automation.Language.NullString]::Value)
        $staged=$null
        if((Get-FileHash -LiteralPath $config -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $candidateCipher -Algorithm SHA256).Hash){throw 'Installed config verification failed; restore the encrypted OperatorBackups copy.'}
        $mode='APPLIED'
    }elseif($Apply){$mode='ALREADY_SUPPORTED'}
    [pscustomobject]@{Mode=$mode;GameRoot=$GameRoot;Schedules=$checkedRows;ExpectedFields=6;LegacyExtraFieldsPreservedAsComments=$extraCount;ExistingBuffReferencesCorrected=$buffFixes;NativeRoundTrip='PASS';OutputCipherVersion=$outputVersion;OriginalSHA256=$originalHash;EncryptedBackup=$backup}
}finally{
    if($staged -and (Test-Path -LiteralPath $staged -PathType Leaf)){Remove-Item -LiteralPath $staged -Force}
    $resolved=[IO.Path]::GetFullPath($work)
    if([string]::Equals([IO.Path]::GetDirectoryName($resolved),$tempBase.TrimEnd('\'),[StringComparison]::OrdinalIgnoreCase) -and [IO.Path]::GetFileName($resolved).StartsWith('JuverTyrannyRepair-',[StringComparison]::Ordinal)){
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}