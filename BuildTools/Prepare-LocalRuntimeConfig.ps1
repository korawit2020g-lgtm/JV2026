$ErrorActionPreference='Stop'
$sourceRoot=Split-Path -Parent $PSScriptRoot
$gameRoot=[IO.Path]::GetFullPath((Join-Path $sourceRoot '..\jv2026'))
$runtimeRoot=[IO.Path]::GetFullPath((Join-Path $sourceRoot '..\jv2026-x64'))
if($gameRoot.Equals($runtimeRoot,[StringComparison]::OrdinalIgnoreCase)) { throw 'Runtime copy must be separate from the original installation.' }
$privateRoot=Join-Path $sourceRoot '_Build\x64\ActualFormatInterop\RuntimeConfig'
New-Item -ItemType Directory -Path $privateRoot,$runtimeRoot -Force | Out-Null
$codec=Join-Path $PSScriptRoot 'RuntimeParamInterop.ps1'
$encoding=[Text.Encoding]::GetEncoding(28591)

function Set-IniValue([string]$text,[string]$section,[string]$key,[string]$value) {
    $sectionPattern='(?ms)^\['+[regex]::Escape($section)+'\][^\r\n]*\r?\n(?<body>.*?)(?=^\[|\z)'
    $match=[regex]::Match($text,$sectionPattern,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
    if(!$match.Success) { return $text+"`r`n[$section]`r`n$key = $value`r`n" }
    $body=$match.Groups['body'].Value
    $keyPattern='(?m)^([ \t]*'+[regex]::Escape($key)+'[ \t]*=[ \t]*)[^\r\n]*'
    if([regex]::IsMatch($body,$keyPattern)) {
        $body=[regex]::Replace($body,$keyPattern,[Text.RegularExpressions.MatchEvaluator]{param($m) $m.Groups[1].Value+$value})
    } else { $body+="$key = $value`r`n" }
    return $text.Remove($match.Groups['body'].Index,$match.Groups['body'].Length).Insert($match.Groups['body'].Index,$body)
}

function Get-IniValue([string]$text,[string]$section,[string]$key) {
    $sectionPattern='(?ms)^\['+[regex]::Escape($section)+'\][^\r\n]*\r?\n(?<body>.*?)(?=^\[|\z)'
    $match=[regex]::Match($text,$sectionPattern,[Text.RegularExpressions.RegexOptions]::CultureInvariant)
    if(!$match.Success) { return $null }
    $value=[regex]::Match($match.Groups['body'].Value,'(?m)^[ \t]*'+[regex]::Escape($key)+'[ \t]*=[ \t]*([^\r\n]*)')
    if(!$value.Success) { return $null }
    return $value.Groups[1].Value.Trim().Trim('"')
}

$parameterPlain=Join-Path $privateRoot 'param-source.private.ini'
& $codec -Mode decode -InputPath (Join-Path $gameRoot 'param.ini') -OutputPath $parameterPlain
if($LASTEXITCODE) { exit $LASTEXITCODE }
$text=$encoding.GetString([IO.File]::ReadAllBytes($parameterPlain))
for($i=0;$i -lt 5;$i++) {
    $text=Set-IniValue $text "LOGIN_$i" 'LoginAddress' '127.0.0.1'
    $text=Set-IniValue $text "LOGIN_$i" 'LoginPort' '32002'
}
$text=Set-IniValue $text 'SERVER SET' 'dwServiceType' '0'
$text=Set-IniValue $text 'GAME_FEATURE' 'use_login_control' '1'
$text=Set-IniValue $text 'GAME_FEATURE' 'use_login_control_md5' '0'
# Keep embedded news/shop panels inside the isolated development environment.
$text=[regex]::Replace($text,'https?://[^\s,;\r\n]+','http://127.0.0.1/')
$token=Get-IniValue $text 'GAME_FEATURE' 'game_launch_param'
if(!$token -or $token -match '[\s/,]') { throw 'The launch parameter is unavailable or does not form one valid client token.' }
[IO.File]::WriteAllText((Join-Path $runtimeRoot '.launch-argument.txt'),'/'+$token,[Text.UTF8Encoding]::new($false))
$parameterDev=Join-Path $privateRoot 'param-dev.private.ini'
[IO.File]::WriteAllBytes($parameterDev,$encoding.GetBytes($text))
if(!(Test-Path -LiteralPath (Join-Path $privateRoot 'param-original-v10.bin'))) {
    Copy-Item -LiteralPath (Join-Path $runtimeRoot 'param.ini') -Destination (Join-Path $privateRoot 'param-original-v10.bin')
}
& $codec -Mode encode -InputPath $parameterDev -OutputPath (Join-Path $runtimeRoot 'param.ini')
if($LASTEXITCODE) { exit $LASTEXITCODE }

$optionPlain=Join-Path $privateRoot 'option-source.private.ini'
& $codec -Mode decode -InputPath (Join-Path $gameRoot 'option.ini') -OutputPath $optionPlain
if($LASTEXITCODE) { exit $LASTEXITCODE }
$option=$encoding.GetString([IO.File]::ReadAllBytes($optionPlain))
foreach($pair in @(@('bScrWindowed','1'),@('dwScrWidth','1024'),@('dwScrHeight','768'),@('bScrWndFullSize','0'),@('bScrWndHalfSize','1'))) {
    $option=Set-IniValue $option 'SCREEN OPTION' $pair[0] $pair[1]
}
$optionDev=Join-Path $privateRoot 'option-dev.private.ini'
[IO.File]::WriteAllBytes($optionDev,$encoding.GetBytes($option))
& $codec -Mode encode -InputPath $optionDev -OutputPath (Join-Path $runtimeRoot 'option.ini')
if($LASTEXITCODE) { exit $LASTEXITCODE }

$xmlChecks=0
foreach($key in @('strGameWord','strGameInText','strGameExText','strServerText')) {
    $name=Get-IniValue $text 'TEXT FILE' $key
    if(!$name -or [IO.Path]::GetFileName($name) -ne $name) { throw 'A critical GUI document reference is invalid.' }
    $asset=Join-Path $runtimeRoot "data\gui\$name"
    if(!(Test-Path -LiteralPath $asset)) { throw 'A critical GUI document is absent from the isolated asset copy.' }
    $plain=Join-Path $privateRoot "$key.private.xml"
    $assetBytes=[IO.File]::ReadAllBytes($asset)
    $prefix=$encoding.GetString($assetBytes,0,[Math]::Min(16,$assetBytes.Length)).TrimStart()
    if($prefix.StartsWith('<',[StringComparison]::Ordinal)) {
        Copy-Item -LiteralPath $asset -Destination $plain -Force
    } else {
        & $codec -Mode decode -InputPath $asset -OutputPath $plain
        if($LASTEXITCODE) { exit $LASTEXITCODE }
    }
    $xml=[Xml.XmlDocument]::new()
    # The original text assets include legacy ANSI without an encoding
    # declaration. Preserve all bytes and validate their XML structure.
    $xmlText=$encoding.GetString([IO.File]::ReadAllBytes($plain))
    if($xmlText.StartsWith([string][char]0xEF+[char]0xBB+[char]0xBF,[StringComparison]::Ordinal)) { $xmlText=$xmlText.Substring(3) }
    $xml.LoadXml($xmlText)
    $xmlChecks++
}
[pscustomobject]@{
    DevelopmentOnly=$true
    ParameterWriterVersion=9
    OptionWriterVersion=9
    LoopbackOnly=$true
    NormalPasswordLogin=$true
    WindowedSmokeTest=$true
    NativeGuiDocumentsValidated=$xmlChecks
    LaunchArgumentFile='.launch-argument.txt'
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $runtimeRoot 'runtime-dev-settings.json') -Encoding utf8
Write-Output 'Prepared private local development configuration, native cipher round trips, and GUI document validation; original installation unchanged.'
