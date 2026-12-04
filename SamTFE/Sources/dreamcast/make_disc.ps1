<#
  Make the Dreamcast disc from Windows without typing the DreamSDK command.
  Runs make_disc.sh in DreamSDK's shell with the KallistiOS environment.

  Usage (from anywhere, usually the repository root):
    .\SamTFE\Sources\dreamcast\make_disc.cmd
    .\SamTFE\Sources\dreamcast\make_disc.cmd -Name test3
    .\SamTFE\Sources\dreamcast\make_disc.cmd -Nightly
    .\SamTFE\Sources\dreamcast\make_disc.cmd -Data D:\DCprojects\SSData

  -Data      game data folder (default D:\DCprojects\SSData-campaign)
  -Name      also copy the disc and its .elf to <DiskDir>\<Name>\<Name>.cdi/.elf,
             with <Name>-commit.txt naming the commit (the .elf turns crash
             screen addresses into function names)
  -Nightly   the same as -Name SSTFEDC_nightly_b<build number>, the number the
             build shows on the main menu (b231+ means it had uncommitted changes)
  -DreamSDK  DreamSDK folder (default D:\DreamSDK)
  -DiskDir   where -Name puts its folder (default D:\DCprojects\disk)

  make_disc.cmd runs this script past PowerShell's script policy.
#>
param(
  [string]$Data = 'D:\DCprojects\SSData-campaign',
  [string]$Name = '',
  [switch]$Nightly,
  [string]$DreamSDK = 'D:\DreamSDK',
  [string]$DiskDir = 'D:\DCprojects\disk'
)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot

# D:\DCprojects\x -> /d/DCprojects/x for DreamSDK's shell
function ConvertTo-MsysPath([string]$path) {
  $full = (Resolve-Path -LiteralPath $path).Path
  if ($full -match '^([A-Za-z]):\\?(.*)$') {
    return '/' + $Matches[1].ToLower() + '/' + ($Matches[2] -replace '\\', '/')
  }
  return ($full -replace '\\', '/')
}

$bash = Join-Path $DreamSDK 'usr\bin\bash.exe'
if (-not (Test-Path -LiteralPath $bash)) { throw "DreamSDK's bash isn't at $bash (use -DreamSDK)" }
if (-not (Test-Path -LiteralPath $Data)) { throw "Data folder not found: $Data (use -Data)" }

$scriptDir = ConvertTo-MsysPath $here
$dataDir = ConvertTo-MsysPath $Data
Write-Host "== Making the disc from $Data"
& $bash -lc "cd '$scriptDir' && source /opt/toolchains/dc/kos/environ.sh && ./make_disc.sh '$dataDir'"
if ($LASTEXITCODE -ne 0) { throw "make_disc.sh failed (exit code $LASTEXITCODE)" }

# the build number BuildInfo.cmake wrote for the .elf that's on the disc
$buildNumber = ''
$buildInfo = Join-Path $here 'build\buildinfo.txt'
if (Test-Path -LiteralPath $buildInfo) { $buildNumber = (Get-Content -LiteralPath $buildInfo)[0] }

if ($Nightly) {
  if (-not $buildNumber) { throw "No build number (build\buildinfo.txt): build the game first" }
  $Name = 'SSTFEDC_nightly_b' + ($buildNumber -replace '\+', 'plus')
}

if ($Name) {
  $out = Join-Path $DiskDir $Name
  New-Item -ItemType Directory -Force -Path $out | Out-Null
  Copy-Item -LiteralPath (Join-Path $here 'build\serioussam.cdi') -Destination (Join-Path $out "$Name.cdi") -Force
  Copy-Item -LiteralPath (Join-Path $here 'build\serioussam.elf') -Destination (Join-Path $out "$Name.elf") -Force
  $commit = git -C $here log -1 --format='%h %s (%cd)' --date=format:'%Y-%m-%d %H:%M'
  $branch = git -C $here rev-parse --abbrev-ref HEAD
  "Build $buildNumber`r`n$branch $commit`r`nData: $Data" | Out-File -LiteralPath (Join-Path $out "$Name-commit.txt") -Encoding ascii
  Write-Host "== Copied $Name.cdi and $Name.elf to $out (build $buildNumber, $branch $commit)"
}
