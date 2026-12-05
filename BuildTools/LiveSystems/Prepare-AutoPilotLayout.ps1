param(
    [Parameter(Mandatory=$true)][string]$InputPath,
    [Parameter(Mandatory=$true)][string]$OutputPath
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ([IO.Path]::GetFullPath($InputPath) -eq [IO.Path]::GetFullPath($OutputPath)) { throw 'Output must be staged separately' }
$utf8 = [Text.UTF8Encoding]::new($false,$true)
$bytes = [IO.File]::ReadAllBytes($InputPath)
$bom = $bytes.Length -ge 3 -and $bytes[0] -eq 0xef -and $bytes[1] -eq 0xbb -and $bytes[2] -eq 0xbf
$text = $utf8.GetString($bytes, $(if($bom){3}else{0}), $bytes.Length-$(if($bom){3}else{0}))
$layout = [ordered]@{
    'AUTO_PILOT_WINDOW'=@(0,0,600,424)
    'AUTO_PILOT_WINDOW_REGION'=@(4,22,592,398)
    'AUTO_PILOT_WINDOW_SETTING'=@(5,23,590,396)
    'AUTO_PILOT_SCAN_RANGE_STATIC'=@(12,35,90,18)
    'AUTO_PILOT_SCAN_RANGE_LINE'=@(320,33,75,22)
    'AUTO_PILOT_SCAN_RANGE_VALUE'=@(322,35,71,18)
    'AUTO_PILOT_ATTACK_SKILL_1'=@(12,88,282,18)
    'AUTO_PILOT_ATTACK_SKILL_2'=@(12,112,282,18)
    'AUTO_PILOT_ATTACK_SKILL_3'=@(12,136,282,18)
    'AUTO_PILOT_ATTACK_SKILL_4'=@(12,160,282,18)
    'AUTO_PILOT_SUPPORT_SKILL_1'=@(306,88,282,18)
    'AUTO_PILOT_SUPPORT_SKILL_2'=@(306,112,282,18)
    'AUTO_PILOT_SUPPORT_SKILL_3'=@(306,136,282,18)
    'AUTO_PILOT_SUPPORT_SKILL_4'=@(306,160,282,18)
    'AUTO_PILOT_FOLLOW_LEADER'=@(12,228,282,18)
    'AUTO_PILOT_AUTO_RECAST'=@(306,228,282,18)
    'AUTO_PILOT_PET_FOOD'=@(12,275,576,18)
    'AUTO_PILOT_BUFF_CARD'=@(12,299,576,18)
    'AUTO_PILOT_QUOTA_TEXT'=@(12,325,576,18)
    'AUTO_PILOT_STATUS_TEXT'=@(12,365,576,20)
    'AUTO_PILOT_BUTTON_TOGGLE'=@(100,393,100,18)
    'AUTO_PILOT_BUTTON_APPLY'=@(250,393,100,18)
    'AUTO_PILOT_BUTTON_CLOSE'=@(400,393,100,18)
    'LIVE_BAR_BOT'=@(172,2,76,22)
    'LIVE_BAR_HUNT'=@(0,2,76,22)
    'LIVE_BAR_AFK'=@(80,2,76,22)
    'LIVE_BAR_SHOP'=@(256,2,76,22)
    'LIVE_BAR_GM'=@(340,2,76,22)
}
foreach ($id in $layout.Keys) {
    $p = $layout[$id]
    $pattern = '(?s)(<CONTROL\b(?=[^>]*\bId="'+[regex]::Escape($id)+'")[^>]*>\s*<WINDOW_POS\b)[^>]*/>'
    $matches = [regex]::Matches($text,$pattern)
    if ($matches.Count -ne 1) { throw "Expected exactly one position for $id, found $($matches.Count)" }
    $replacement = '${1} X="'+$p[0]+'" Y="'+$p[1]+'" W="'+$p[2]+'" H="'+$p[3]+'" />'
    $text = [regex]::Replace($text,$pattern,$replacement)
}
# Match the slider hit area and displayed image while preserving texture definitions.
foreach ($entry in @(@('AUTO_PILOT_SCAN_RANGE_PROGRESS_DUMMY',42),@('AUTO_PILOT_SCAN_RANGE_PROGRESS',47))) {
    $id=$entry[0]; $y=$entry[1]
    $pattern='(?s)(<CONTROL\b(?=[^>]*\bId="'+[regex]::Escape($id)+'")[^>]*>\s*<WINDOW_POS\b)[^>]*/>'
    if ([regex]::Matches($text,$pattern).Count -ne 1) { throw "Missing slider position $id" }
    $height=if($id -like '*DUMMY'){15}else{5}
    $text=[regex]::Replace($text,$pattern,('${1} X="110" Y="'+$y+'" W="195" H="'+$height+'" />'))
}
$headings = [ordered]@{
    'AUTO_PILOT_HEADING_ATTACK'=@(12,65,282,18)
    'AUTO_PILOT_HEADING_BUFF'=@(306,65,282,18)
    'AUTO_PILOT_PASSIVE_INFO'=@(12,184,576,18)
    'AUTO_PILOT_HEADING_PARTY'=@(12,206,576,18)
    'AUTO_PILOT_HEADING_ITEMS'=@(12,253,576,18)
    'AUTO_PILOT_TIME_CARD_INFO'=@(12,345,576,18)
}
$newControls = [Collections.Generic.List[string]]::new()
foreach ($id in $headings.Keys) {
    if ($text -match ('Id="'+[regex]::Escape($id)+'"')) { throw "Already present: $id" }
    $p=$headings[$id]
    $newControls.Add('<CONTROL Local="Common" Id="'+$id+'"><WINDOW_POS X="'+$p[0]+'" Y="'+$p[1]+'" W="'+$p[2]+'" H="'+$p[3]+'" /></CONTROL>')
}
if ([regex]::Matches($text,'</INTERFACE\s*>').Count -ne 1) { throw 'Unexpected interface document root' }
$newline=if($text.Contains("`r`n")){"`r`n"}else{"`n"}
$text=[regex]::Replace($text,'</INTERFACE\s*>',(($newControls -join $newline)+$newline+'</INTERFACE>'))
[void]([xml]$text)
$out=$utf8.GetBytes($text)
if($bom){$out=[byte[]](@(0xef,0xbb,0xbf)+$out)}
$outDir=[IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($OutputPath))
[void][IO.Directory]::CreateDirectory($outDir)
[IO.File]::WriteAllBytes($OutputPath,$out)
[PSCustomObject]@{Result='PASS';Input=$InputPath;Output=$OutputPath;ControlsUpdated=$layout.Count+2;HeadingsAdded=$headings.Count;SHA256=(Get-FileHash -LiteralPath $OutputPath -Algorithm SHA256).Hash}
