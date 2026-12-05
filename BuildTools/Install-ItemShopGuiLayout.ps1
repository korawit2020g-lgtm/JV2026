[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$GuiPath,
    [Parameter(Mandatory=$true)][string]$AssetPath,
    [switch]$ValidateOnly
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
$target=[IO.Path]::GetFullPath($GuiPath).TrimEnd('\','/')
$assets=[IO.Path]::GetFullPath($AssetPath).TrimEnd('\','/')
if(-not(Test-Path -LiteralPath $target -PathType Container)){throw 'GuiPath must be an existing client Data\Gui directory.'}
if(-not(Test-Path -LiteralPath $assets -PathType Container)){throw 'AssetPath must contain the source item-shop GUI assets.'}
$utf8=[Text.UTF8Encoding]::new($false,$true)

function Parse-Xml([string]$Text){
    $doc=[Xml.XmlDocument]::new()
    $doc.PreserveWhitespace=$true
    $doc.XmlResolver=$null
    $doc.LoadXml($Text)
    return ,$doc
}
function Read-State([string]$Directory,[string]$Name,[bool]$Required=$true){
    if($Name -notmatch '^[a-zA-Z0-9_]+\.xml$'){throw 'Unexpected GUI filename.'}
    $path=[IO.Path]::GetFullPath((Join-Path $Directory $Name))
    if(-not $path.StartsWith($Directory+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'GUI path escaped its intended directory.'}
    if(-not(Test-Path -LiteralPath $path -PathType Leaf)){
        if($Required){throw "Missing GUI input: $Name"}
        return [pscustomobject]@{Path=$path;Text='';Bom=$false;Exists=$false}
    }
    $bytes=[IO.File]::ReadAllBytes($path)
    $bom=$bytes.Length -ge 3 -and $bytes[0] -eq 239 -and $bytes[1] -eq 187 -and $bytes[2] -eq 191
    $text=$utf8.GetString($bytes)
    if($bom){$text=$text.Substring(1)}
    $null=Parse-Xml $text
    return [pscustomobject]@{Path=$path;Text=$text;Bom=$bom;Exists=$true}
}
function Merge-Anchor([string]$Text,[Xml.XmlElement]$Source){
    $id=$Source.GetAttribute('Id')
    $pattern='<CONTROL\b(?=[^>]*\bLocal="Common")(?=[^>]*\bId="'+[regex]::Escape($id)+'")[^>]*>.*?</CONTROL>'
    $matches=[regex]::Matches($Text,$pattern,[Text.RegularExpressions.RegexOptions]::Singleline)
    if($matches.Count -gt 1){throw "Duplicate existing Common GUI anchor: $id"}
    if($matches.Count -eq 0){return $Text.Replace('</INTERFACE>','  '+$Source.OuterXml+"`r`n</INTERFACE>")}
    $control=$matches[0].Value
    $position=$Source.SelectSingleNode('WINDOW_POS')
    $positionPattern='<WINDOW_POS\b[^>]*/>'
    if([regex]::Matches($control,$positionPattern).Count -ne 1){throw "Invalid existing WINDOW_POS: $id"}
    $replacement=[regex]::Replace($control,$positionPattern,[Text.RegularExpressions.MatchEvaluator]{param($m) $position.OuterXml})
    return $Text.Substring(0,$matches[0].Index)+$replacement+$Text.Substring($matches[0].Index+$matches[0].Length)
}

$source04=Read-State $assets 'uiinnercfg04.xml'
$sourceFragment=Read-State $assets 'uiitemshop_live.xml'
$sourceShortcuts=Read-State $assets 'uifeature_shortcuts.xml'
$sourceCategories=Read-State $assets 'itemshop_categories.xml'
$sourceTextures=Read-State $assets 'uiinnertexturelist.xml'
$positions=Parse-Xml $source04.Text
$fragment=Parse-Xml $sourceFragment.Text
$shortcuts=Parse-Xml $sourceShortcuts.Text
$category=Parse-Xml $sourceCategories.Text
$textures=Parse-Xml $sourceTextures.Text
if($category.DocumentElement.Name -ne 'ITEMSHOP_CATEGORIES'){throw 'Invalid category configuration root.'}
if($textures.DocumentElement.Name -ne 'TEXTURE_LIST'){throw 'Invalid texture configuration root.'}
$plan=[ordered]@{}
foreach($name in @('uiinnercfg04.xml','uiinnercfg06.xml','uixmllist.xml','uiinnertexturelist.xml')){$plan[$name]=Read-State $target $name}
foreach($name in @('uiitemshop_live.xml','uifeature_shortcuts.xml','itemshop_categories.xml')){$plan[$name]=Read-State $target $name $false}

$ids=@('GAME_ITEM_SHOP_PAGE_CATEGORY_LINE','GAME_ITEM_SHOP_PAGE_ITEM_LINE','GAME_ITEM_SHOP_PAGE_NUM_TEXT','GAME_ITEM_SHOP_PRE_PAGE_BUTTON','GAME_ITEM_SHOP_NEXT_PAGE_BUTTON',
    'GAME_ITEM_SHOP_PAGE_POINT_LINE','GAME_ITEM_SHOP_PAGE_POINT_INFO','GAME_ITEM_SHOP_PAGE_PREVIEW_LINE',
    'GAME_ITEM_SHOP_ITEM_LIST_NODE_BACK','GAME_ITEM_SHOP_ITEM_LIST_NODE_SELECT','GAME_ITEM_SHOP_ITEM_LIST_NODE_IMAGE','GAME_ITEM_SHOP_ITEM_LIST_NODE_NAME',
    'GAME_ITEM_SHOP_ITEM_LIST_NODE_PRICE','GAME_ITEM_SHOP_ITEM_LIST_NODE_STOCK','GAME_ITEM_SHOP_ITEM_LIST_NODE_BUY_BUTTON')
for($i=0;$i -lt 14;$i++){$ids+=('GAME_ITEM_SHOP_PAGE_ITEM_{0:d2}' -f $i)}
foreach($id in $ids){
    $nodes=$positions.SelectNodes('/INTERFACE/CONTROL[@Local="Common" and @Id="'+$id+'"]')
    if($nodes.Count -ne 1){throw "Source anchor must occur once: $id"}
    $plan['uiinnercfg04.xml'].Text=Merge-Anchor $plan['uiinnercfg04.xml'].Text $nodes[0]
}
foreach($node in @($fragment.SelectNodes('/INTERFACE/CONTROL'))+@($shortcuts.SelectNodes('/INTERFACE/CONTROL'))){
    if($node.GetAttribute('Local') -ne 'Common'){throw 'Shop fragment must contain Common anchors only.'}
    # These owned controls include new textures as well as positions. Replace
    # only their matching blocks and preserve unrelated GUI bytes verbatim.
    $id=$node.GetAttribute('Id')
    $pattern='<CONTROL\b(?=[^>]*\bLocal="Common")(?=[^>]*\bId="'+[regex]::Escape($id)+'")[^>]*>.*?</CONTROL>'
    $matches=[regex]::Matches($plan['uiinnercfg06.xml'].Text,$pattern,[Text.RegularExpressions.RegexOptions]::Singleline)
    if($matches.Count -gt 1){throw "Duplicate existing Common GUI anchor: $id"}
    if($matches.Count -eq 0){$plan['uiinnercfg06.xml'].Text=$plan['uiinnercfg06.xml'].Text.Replace('</INTERFACE>','  '+$node.OuterXml+"`r`n</INTERFACE>")}
    else{
        $text=$plan['uiinnercfg06.xml'].Text;$match=$matches[0]
        $plan['uiinnercfg06.xml'].Text=$text.Substring(0,$match.Index)+$node.OuterXml+$text.Substring($match.Index+$match.Length)
    }
}
$plan['uiitemshop_live.xml'].Text=$sourceFragment.Text
$plan['uifeature_shortcuts.xml'].Text=$sourceShortcuts.Text
# Both GUI parsers consume these controls: legacy reads the inline texture,
# while the modern control map resolves its Id in the shared texture list.
$ownedTextures=@{}
foreach($node in @($fragment.SelectNodes('/INTERFACE/CONTROL/TEXTURE'))+@($shortcuts.SelectNodes('/INTERFACE/CONTROL/TEXTURE'))){
    $id=$node.GetAttribute('Id')
    if($id -notmatch '^SHOP_POLISH_TEX_[A-Z0-9_]+$'){throw 'Missing or invalid owned texture reference.'}
    if($ownedTextures.ContainsKey($id)){throw "Duplicate source texture reference: $id"}
    $definitions=$textures.SelectNodes('/TEXTURE_LIST/CONTROL[@Id="'+$id+'"]')
    if($definitions.Count -ne 1){throw "Source texture definition must occur once: $id"}
    $definition=$definitions[0]
    if(-not $definition.SelectSingleNode('TEXTURE') -or -not $definition.SelectSingleNode('TEXTURE_POS')){throw "Incomplete texture definition: $id"}
    $pattern='<CONTROL\b(?=[^>]*\bId="'+[regex]::Escape($id)+'")[^>]*>.*?</CONTROL>'
    $matches=[regex]::Matches($plan['uiinnertexturelist.xml'].Text,$pattern,[Text.RegularExpressions.RegexOptions]::Singleline)
    if($matches.Count -gt 1){throw "Duplicate existing texture definition: $id"}
    if($matches.Count -eq 0){$plan['uiinnertexturelist.xml'].Text=$plan['uiinnertexturelist.xml'].Text.Replace('</TEXTURE_LIST>','  '+$definition.OuterXml+"`r`n</TEXTURE_LIST>")}
    else{
        $text=$plan['uiinnertexturelist.xml'].Text;$match=$matches[0]
        $plan['uiinnertexturelist.xml'].Text=$text.Substring(0,$match.Index)+$definition.OuterXml+$text.Substring($match.Index+$match.Length)
    }
    $ownedTextures[$id]=$true
}
# Category labels/order/visibility are user-editable settings. Install defaults
# only when the client has no category configuration yet.
if(-not $plan['itemshop_categories.xml'].Exists){$plan['itemshop_categories.xml'].Text=$sourceCategories.Text}

# The legacy ui04/ui06 parser and modern uixmllist parser have separate maps.
# Register the fragment once in the modern map and reject collisions with any other listed file.
$list=Parse-Xml $plan['uixmllist.xml'].Text
foreach($fragmentName in @('uiitemshop_live.xml','uifeature_shortcuts.xml')){
    $registrations=@($list.SelectNodes('/INTERFACE/UIXML')|Where-Object{$_.InnerText.Trim() -ieq $fragmentName})
    if($registrations.Count -gt 1){throw ($fragmentName+' is registered more than once.')}
    if($registrations.Count -eq 0){$plan['uixmllist.xml'].Text=$plan['uixmllist.xml'].Text.Replace('</INTERFACE>',('  <UIXML>'+ $fragmentName +"</UIXML>`r`n</INTERFACE>"))}
}
$list=Parse-Xml $plan['uixmllist.xml'].Text
$modernIds=@{}
foreach($entry in $list.SelectNodes('/INTERFACE/UIXML')){
    $name=$entry.InnerText.Trim()
    if($name -notmatch '^[a-zA-Z0-9_]+\.xml$'){throw "Unexpected registered GUI filename: $name"}
    if($plan.Contains($name)){$text=$plan[$name].Text}else{$text=(Read-State $target $name).Text}
    $doc=Parse-Xml $text
    foreach($node in $doc.SelectNodes('/INTERFACE/CONTROL')){
        $id=$node.GetAttribute('Id')
        if($modernIds.ContainsKey($id)){throw "Modern GUI duplicate ID $id in $name and $($modernIds[$id]). No files written."}
        $modernIds[$id]=$name
    }
}
foreach($entry in $plan.GetEnumerator()){
    $null=Parse-Xml $entry.Value.Text
}
$changed=0
foreach($entry in $plan.GetEnumerator()){
    $state=$entry.Value
    $original=if($state.Exists){(Read-State $target $entry.Key).Text}else{''}
    if($state.Text -ceq $original){continue}
    $changed++
    if(-not $ValidateOnly){
        $bytes=$utf8.GetBytes($state.Text)
        if($state.Bom){$bytes=[byte[]](@(239,187,191)+$bytes)}
        [IO.File]::WriteAllBytes($state.Path,$bytes)
    }
}
[pscustomobject]@{Result=if($ValidateOnly){'VALIDATED'}else{'INSTALLED'};ChangedFiles=$changed;ProductAnchors=$ids.Count;ShopAnchors=$fragment.SelectNodes('/INTERFACE/CONTROL').Count;ShortcutAnchors=$shortcuts.SelectNodes('/INTERFACE/CONTROL').Count;TextureDefinitions=$ownedTextures.Count;ModernAnchors=$modernIds.Count;CategorySettingsPreserved=$plan['itemshop_categories.xml'].Exists;GuiPath=$target}
