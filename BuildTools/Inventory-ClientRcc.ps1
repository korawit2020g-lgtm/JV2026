param(
    [string]$InputRoot='D:\Juver2010\jv2026',
    [string]$OutputFinal='D:\Juver2010\jv2026\client',
    [string]$ReportPath
)
$ErrorActionPreference='Stop'
$sourceRoot=Split-Path -Parent $PSScriptRoot
if(!$ReportPath){$ReportPath=Join-Path $sourceRoot '_Build\x64\ClientRcc\asset-plan.json'}
$inputFull=[IO.Path]::GetFullPath($InputRoot).TrimEnd('\')
$outputFull=[IO.Path]::GetFullPath($OutputFinal).TrimEnd('\')
$reportFull=[IO.Path]::GetFullPath($ReportPath)
if($reportFull.StartsWith($inputFull+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Audit report must remain outside runtime assets'}
$groups=[Collections.Generic.List[object]]::new()
$byName=[Collections.Generic.Dictionary[string,object]]::new([StringComparer]::OrdinalIgnoreCase)
function AddGroup([string]$name,[string]$root,[string]$archive,[string[]]$extensions,[string]$consumer){
    $g=[ordered]@{name=$name;sourceRoot=$root;archive=$archive;extensions=$extensions;consumer=$consumer;files=[Collections.Generic.List[object]]::new();bytes=[long]0;caseCollisions=0;maxMemberBytes=0}
    $groups.Add($g);$byName.Add($name,$g)
}
AddGroup 'GLogic' 'data\glogic' 'data\glogic\GLogic.rcc' @('.asf','.charset','.ini','.crowsale','.bp','.npcshop','.npcex','.classconst','.bin','.mnsf','.txt','.charclass','.isf','.ims','.mst','.cpshop','.cshop','.hlp','.sdsf','.sgsf','.ssf','.tsf') 'GLogicData LoadData(FALSE), native serial/text loaders'
AddGroup 'Quest' 'data\glogic\quest' 'data\glogic\quest\Quest.rcc' @('.qst','.lst') 'GLQuestMan (quest.lst and QST)'
AddGroup 'Level' 'data\glogic\level' 'data\glogic\level\Level.rcc' @('.lev') 'GLLevelFile / GLLandManClient'
AddGroup 'NpcTalk' 'data\glogic\npctalk' 'data\glogic\npctalk\NpcTalk.rcc' @('.ntk') 'CNpcDialogueSet'
AddGroup 'Animation' 'data\animation' 'data\animation\Animation.rcc' @('.cfg') 'SANIMCONINFO; BIN/X remain direct files'
AddGroup 'Effect' 'data\effect' 'data\effect\Effect.rcc' @('.egp') 'DxEffSinglePropGMan'
AddGroup 'EffectChar' 'data\effect\char' 'data\effect\char\EffectChar.rcc' @('.effskin','.effskin_a') 'DxEffcharDataMan / self / keep effect metadata'
AddGroup 'Map' 'data\map' 'data\map\Map.rcc' @('.mmp') 'GLMapAxisInfo; textual loader uses flat basename; root entries remain canonical'
AddGroup 'SkinObject' 'data\skinobject' 'data\skinobject\SkinObject.rcc' @('.abf','.abl','.aps','.chf','.cps','.vcf','.vps') 'Skin char/piece, attached-bone/link, vehicle native metadata'
AddGroup 'PublicLoot' 'data\glogic\genitem' 'data\glogicserver\GLogicServer.rcc' @('.genitem') 'SGENITEM/SQTGENITEM via original server archive selector; PUBLIC LOOT ONLY'
$direct=[Collections.Generic.List[object]]::new()
$excluded=[Collections.Generic.List[object]]::new()
$allPaths=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$allBasenames=[Collections.Generic.Dictionary[string,object]]::new([StringComparer]::OrdinalIgnoreCase)
$rootStats=[Collections.Generic.Dictionary[string,object]]::new([StringComparer]::OrdinalIgnoreCase)
$clearJunk=@('.csv','.xlsx','.xls','.rar','.zip','.7z','.rcc','.bak','.old','.tmp','.log','.pdb','.obj','.pch','.exe','.dll','.lnk','.dmp','.sql','.psd','.sln','.vcxproj')
$directRoots=@('animation','effect','engine','gui','help','map','materials','object','piece','shaders','skeleton','skin','skinobject','visualmaterial')
$fullCaseCollisions=0;$maxPathBytes=0;$maxRelativeBytes=0;$nonAsciiIncluded=0
$ansi=[Text.Encoding]::GetEncoding(949)
$strictAnsi=[Text.Encoding]::GetEncoding(949,[Text.EncoderFallback]::ExceptionFallback,[Text.DecoderFallback]::ExceptionFallback)
$legacyUnencodable=[Collections.Generic.List[string]]::new()
function Reject([string]$relative,[long]$bytes,[string]$why){$excluded.Add([ordered]@{source=$relative;bytes=$bytes;reason=$why})}
foreach($assetRoot in @('data','textures')){
    $absolute=Join-Path $inputFull $assetRoot
    foreach($path in [IO.Directory]::EnumerateFiles($absolute,'*',[IO.SearchOption]::AllDirectories)){
        $info=[IO.FileInfo]::new($path);$rel=$path.Substring($inputFull.Length+1).Replace('/','\')
        if(!$allPaths.Add($rel)){$fullCaseCollisions++}
        $parts=$rel.Split('\');$bucket=if($parts[0] -eq 'data' -and $parts.Length -gt 2){'data\'+$parts[1]}else{$parts[0]}
        if(!$rootStats.ContainsKey($bucket)){$rootStats[$bucket]=[ordered]@{root=$bucket;files=0;bytes=[long]0}}
        $rootStats[$bucket].files++;$rootStats[$bucket].bytes+=$info.Length
        $name=$info.Name;$extension=$info.Extension.ToLowerInvariant()
        if($rel.StartsWith('data\glogicserver\',[StringComparison]::OrdinalIgnoreCase)){Reject $rel $info.Length 'original server-only/secret root omitted';continue}
        if($rel.StartsWith('data\editor\',[StringComparison]::OrdinalIgnoreCase)){Reject $rel $info.Length 'editor-only inputs';continue}
        if($extension -in $clearJunk -or $name.Equals('desktop.ini',[StringComparison]::OrdinalIgnoreCase) -or $name.Equals('thumbs.db',[StringComparison]::OrdinalIgnoreCase)) {Reject $rel $info.Length 'clear source/document/archive/cache/build artifact';continue}
        if([regex]::IsMatch($rel,'(?i)(backup|_before|(^|\\)~\$)',[Text.RegularExpressions.RegexOptions]::CultureInvariant)){Reject $rel $info.Length 'explicit backup/temporary name';continue}
        if($rel.IndexOf([char]0) -ge 0 -or [IO.Path]::IsPathRooted($rel) -or @($parts|Where-Object {$_ -eq '..' -or $_ -eq '.'}).Count){throw 'Unsafe relative asset path'}
        $group=$null
        if($rel.StartsWith('data\glogic\',[StringComparison]::OrdinalIgnoreCase)){
            if($parts.Length -eq 3){$group=$byName['GLogic']}
            elseif($parts[2].Equals('quest',[StringComparison]::OrdinalIgnoreCase)){$group=$byName['Quest']}
            elseif($parts[2].Equals('level',[StringComparison]::OrdinalIgnoreCase)){$group=$byName['Level']}
            elseif($parts[2].Equals('npctalk',[StringComparison]::OrdinalIgnoreCase)){$group=$byName['NpcTalk']}
            elseif($parts[2].Equals('genitem',[StringComparison]::OrdinalIgnoreCase)){$group=$byName['PublicLoot']}
            else {Reject $rel $info.Length 'unmapped GLogic subdirectory';continue}
            if($extension -notin $group.extensions){Reject $rel $info.Length 'not a native client GLogic consumer extension';continue}
        }
        elseif($rel.StartsWith('data\animation\',[StringComparison]::OrdinalIgnoreCase) -and $extension -eq '.cfg'){$group=$byName['Animation']}
        elseif($rel.StartsWith('data\effect\char\',[StringComparison]::OrdinalIgnoreCase) -and $extension -in $byName['EffectChar'].extensions){$group=$byName['EffectChar']}
        elseif($rel.StartsWith('data\effect\',[StringComparison]::OrdinalIgnoreCase) -and $extension -eq '.egp'){$group=$byName['Effect']}
        elseif($rel.StartsWith('data\map\',[StringComparison]::OrdinalIgnoreCase) -and $extension -eq '.mmp'){$group=$byName['Map']}
        elseif($rel.StartsWith('data\skinobject\',[StringComparison]::OrdinalIgnoreCase) -and $extension -in $byName['SkinObject'].extensions){$group=$byName['SkinObject']}
        elseif($parts[0] -eq 'data' -and $parts[1] -notin $directRoots){Reject $rel $info.Length 'unmapped data root';continue}
        $maxPathBytes=[Math]::Max($maxPathBytes,$ansi.GetByteCount($path));$maxRelativeBytes=[Math]::Max($maxRelativeBytes,$ansi.GetByteCount($rel))
        if($rel -match '[^\u0000-\u007f]'){$nonAsciiIncluded++;try{$null=$strictAnsi.GetByteCount($rel)}catch{$legacyUnencodable.Add($rel)}}
        if(!$allBasenames.ContainsKey($name)){$allBasenames[$name]=[Collections.Generic.List[string]]::new()};$allBasenames[$name].Add($rel)
        if($group){
            $member=$rel.Substring($group.sourceRoot.Length+1)
            if($group.name -eq 'PublicLoot'){$member=$name}
            $group.files.Add([ordered]@{source=$rel;member=$member;bytes=$info.Length;lastWriteUtc=$info.LastWriteTimeUtc.ToString('o')})
            $group.bytes+=$info.Length;$group.maxMemberBytes=[Math]::Max($group.maxMemberBytes,$ansi.GetByteCount($member))
        }else{$direct.Add([ordered]@{source=$rel;dest=$rel;bytes=$info.Length;lastWriteUtc=$info.LastWriteTimeUtc.ToString('o')})}
    }
}
$archiveTotal=[long]0;$entryTotal=0
foreach($group in $groups){
    $keys=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach($file in $group.files){if(!$keys.Add($file.member)){$group.caseCollisions++}}
    if($group.caseCollisions){throw ('Archive case collision: '+$group.archive)}
    if($group.files.Count -ge 65535 -or $group.bytes+$group.files.Count*1024 -ge 0xffffffffL){throw ('Archive would exceed conservative ZIP32 limits: '+$group.archive)}
    $archiveTotal+=$group.bytes;$entryTotal+=$group.files.Count
}
$cross=@($allBasenames.GetEnumerator()|Where-Object {$_.Value.Count -gt 1})
$mapNested=@($byName['Map'].files|Where-Object {$_.member.Contains('\')})
$scannedTotal=[long]0;foreach($item in $rootStats.Values){$scannedTotal+=$item['bytes']}
$directTotal=[long]0;foreach($item in $direct){$directTotal+=$item['bytes']}
$excludedTotal=[long]0;foreach($item in $excluded){$excludedTotal+=$item['bytes']}
$duplicateFiles=0;foreach($item in $cross){$duplicateFiles+=$item.Value.Count}
if($scannedTotal -ne $archiveTotal+$directTotal+$excludedTotal){throw 'Asset byte accounting does not balance'}
$stats=[ordered]@{scannedFiles=$allPaths.Count;scannedBytes=$scannedTotal;archiveGroups=$groups.Count;archiveEntries=$entryTotal;archiveInputBytes=$archiveTotal;directFiles=$direct.Count;directBytes=$directTotal;excludedFiles=$excluded.Count;excludedBytes=$excludedTotal;fullPathCaseCollisions=$fullCaseCollisions;crossRootBasenameDuplicateGroups=$cross.Count;crossRootBasenameFiles=$duplicateFiles;maxIncludedAbsoluteCp949Bytes=$maxPathBytes;maxIncludedRelativeCp949Bytes=$maxRelativeBytes;nonAsciiIncludedPaths=$nonAsciiIncluded;legacyCp949UnencodablePaths=@($legacyUnencodable);mapNestedBasenameOnlyConsumerEntries=$mapNested.Count}
$plan=[ordered]@{schemaVersion=1;inputRoot=$inputFull;outFinal=$outputFull;generatedAtUtc=[DateTime]::UtcNow.ToString('o');operation='read-only source inventory; no runtime writes';groups=$groups;directFiles=$direct;excludedFiles=$excluded;statistics=$stats;sourceRootStatistics=@($rootStats.Values);crossRootBasenameDuplicateSamples=@($cross|Select-Object -First 20|ForEach-Object {[ordered]@{name=$_.Key;paths=@($_.Value)}});notes=@('Enable use_rcc only in staged Client launcher, never change master flags.','Build fresh archives from these canonical loose source files, not old RCC payloads.','Archive entries preserve relative spelling and backslashes. PublicLoot is intentionally flat for gltexfile basename lookup.','Map has root canonical entries plus nested alternate entries: basename-only textual loader addresses root entries only. Do not flatten and overwrite root metadata.','Animation BIN/X, model MXF/X, world WLD/WLD sidecars, textures, XML/GUI, engine/shader/material/help remain direct.','Original data/glogicserver omitted completely: sanitized GLogicServer.rcc contains public genitem ONLY; do not include GMCommandPass, events, attendance, EXP, period or server settings.','CSV in this tree is editor import/export or diagnostic output, not normal GameClient startup input.','Top-level param.ini, executable and x64 runtime DLLs are outside asset plan; package those separately from explicit trusted paths.','Input enumeration covers only data and textures; never recurses into existing client/server/cache/Logs/Bug/OperatorBackups roots.')}
if($fullCaseCollisions){throw 'Ordinal case-insensitive source path collision'}
New-Item -ItemType Directory -Path (Split-Path -Parent $reportFull) -Force | Out-Null
[IO.File]::WriteAllText($reportFull,($plan|ConvertTo-Json -Depth 10),[Text.UTF8Encoding]::new($false))
$stats|ConvertTo-Json -Compress
Write-Output ('Read-only asset plan: '+$reportFull)
