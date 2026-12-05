# Opens only the operator configuration GUI. Never starts a game/server process.
[CmdletBinding()]
param([string]$RuntimeRoot=(Split-Path -Parent $PSScriptRoot))
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2.0
$RuntimeRoot=(Resolve-Path -LiteralPath $RuntimeRoot).ProviderPath
if(!(Test-Path -LiteralPath $RuntimeRoot -PathType Container)){throw 'RuntimeRoot must be an existing Server directory.'}
if($RuntimeRoot.Contains('"')){throw 'RuntimeRoot cannot contain a double quote.'}
$executable=Join-Path $PSScriptRoot 'ServerSetting.exe'
if(!(Test-Path -LiteralPath $executable -PathType Leaf)){throw 'ServerSetting.exe must be beside this script.'}
# DLLs are loaded beside the EXE; the runtime root selects output/data paths.
$arguments='--runtime-root "'+$RuntimeRoot.TrimEnd('\')+'\."'
Start-Process -FilePath $executable -ArgumentList $arguments -WorkingDirectory $RuntimeRoot -WindowStyle Normal | Out-Null