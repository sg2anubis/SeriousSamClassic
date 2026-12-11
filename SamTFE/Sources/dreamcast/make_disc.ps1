<#
  Make the Dreamcast disc from Windows without typing the DreamSDK command.
  Runs make_disc.sh in DreamSDK's shell with the KallistiOS environment.

  Usage (from anywhere, usually the repository root):
    .\SamTFE\Sources\dreamcast\make_disc.cmd
    .\SamTFE\Sources\dreamcast\make_disc.cmd -Name test3
    .\SamTFE\Sources\dreamcast\make_disc.cmd -Nightly
    .\SamTFE\Sources\dreamcast\make_disc.cmd -Nightly -Prepared
    .\SamTFE\Sources\dreamcast\make_disc.cmd -Data D:\DCprojects\SSData

  -Data      game data folder (default D:\DCprojects\SSData-campaign)
  -Name      also copy the disc and its .elf to <DiskDir>\<Name>\<Name>.cdi/.elf,
             with <Name>-commit.txt naming the commit (the .elf turns crash
             screen addresses into function names)
  -Nightly   the same as -Name SSTFEDC_nightly_b<build number>, the number the
             build shows on the main menu (b231+ means it had uncommitted changes)
  -Prepared  put a prepared 1_00c.gro on the disc (prepare_stock_ram_gro.py,
             needs Python 3 for Windows): sounds already in ADPCM
             (--adpcm-sounds), model frames already 8-bit (--model-frames-8bit)
             and, if pvrtex is found, every level's big
             textures in the PowerVR's own formats (--native-textures). The data folder
             isn't changed; the archive is made in build\prepared\.
             -Prepared also turns on the speed trials that passed in Flycast
             (brushstrips directbrushes inlinebrushbounds reuseindexeddefaults
             packedbitmapblur fusemodelpack batchscancounters); -NoTrials
             leaves them off.
  -PrepareOptions  the prepare_stock_ram_gro.py options to use instead
  -PvrTex    pvrtex.exe for the Karnak textures (default: looked for in DreamSDK)
  -DreamSDK  DreamSDK folder (default D:\DreamSDK)
  -DiskDir   where -Name puts its folder (default D:\DCprojects\disk)
  -Options   extra DCOPTS.TXT switches for this disc, in quotes, e.g.
             -Options "nodiscsectors trimmenumemory" (added after the trials)

  make_disc.cmd runs this script past PowerShell's script policy.
#>
param(
  [string]$Data = 'D:\DCprojects\SSData-campaign',
  [string]$Name = '',
  [switch]$Nightly,
  [switch]$Prepared,
  [string]$PrepareOptions = '',
  [switch]$NoTrials,
  [string]$PvrTex = '',
  [string]$DreamSDK = 'D:\DreamSDK',
  [string]$DiskDir = 'D:\DCprojects\disk',
  [string]$Options = ''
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

$extraOpts = @()
$bash = Join-Path $DreamSDK 'usr\bin\bash.exe'
if (-not (Test-Path -LiteralPath $bash)) { throw "DreamSDK's bash isn't at $bash (use -DreamSDK)" }
if (-not (Test-Path -LiteralPath $Data)) { throw "Data folder not found: $Data (use -Data)" }

$scriptDir = ConvertTo-MsysPath $here
$dataDir = ConvertTo-MsysPath $Data
$preparedEnv = ''
$preparedNote = ''
if ($Prepared) {
  # Python 3 for Windows: the py launcher, or python3 / python on PATH
  $pyExe = $null
  $pyArgs = @()
  foreach ($candidate in @('py -3', 'python3', 'python')) {
    $parts = @($candidate -split ' ')
    if (-not (Get-Command $parts[0] -ErrorAction SilentlyContinue)) { continue }
    $extra = @($parts | Select-Object -Skip 1)
    try {
      $version = & $parts[0] @($extra + @('-c', 'import sys; print(sys.version_info[0])')) 2>$null
      if ($LASTEXITCODE -eq 0 -and "$version".Trim() -eq '3') { $pyExe = $parts[0]; $pyArgs = $extra; break }
    } catch { }
  }
  if (-not $pyExe) { throw "-Prepared needs Python 3 for Windows (py or python on PATH)" }
  # $prepArgs, not $options: PowerShell names ignore case, and $options would
  # overwrite the -Options parameter (that dropped every -Options switch from
  # -Prepared discs until b676)
  $prepArgs = @()
  if ($PrepareOptions) {
    $prepArgs = $PrepareOptions -split '\s+' | Where-Object { $_ }
  } else {
    $prepArgs = @('--adpcm-sounds', '--model-frames-8bit')
    if (-not $PvrTex) {
      $found = Get-ChildItem -Path (Join-Path $DreamSDK 'opt\toolchains\dc') -Recurse -Filter 'pvrtex.exe' `
               -ErrorAction SilentlyContinue | Select-Object -First 1
      if ($found) { $PvrTex = $found.FullName }
    }
    # every level's big textures in the PowerVR's own formats (VQ / PAL8)
    $worlds = @(Get-ChildItem -Path (Join-Path $Data 'Levels') -Filter '*.wld' -ErrorAction SilentlyContinue |
                Sort-Object Name | ForEach-Object { $_.FullName })
    if ($PvrTex -and (Test-Path -LiteralPath $PvrTex) -and $worlds.Count -gt 0) {
      $prepArgs += @('--native-textures') + $worlds + @('--pvrtex', $PvrTex)
    } else {
      Write-Host "== No pvrtex.exe or no Levels\*.wld: textures stay as they are (use -PvrTex)"
    }
  }
  $prepDir = Join-Path $here 'build\prepared'
  New-Item -ItemType Directory -Force -Path $prepDir | Out-Null
  $preparedGro = Join-Path $prepDir '1_00c.gro'
  Remove-Item -LiteralPath $preparedGro -Force -ErrorAction SilentlyContinue
  # pvrtex.exe is built inside DreamSDK and needs its runtime DLLs (libstdc++,
  # libgcc, msys-2.0 ...), which are only on PATH inside DreamSDK's shell.
  # Without them Windows fails it with 0xC0000135 (exit code 3221225781).
  $dllDirs = @('mingw64\bin', 'mingw32\bin', 'usr\bin', 'bin', 'opt\toolchains\dc\bin') |
             ForEach-Object { Join-Path $DreamSDK $_ } | Where-Object { Test-Path -LiteralPath $_ }
  if ($PvrTex) { $dllDirs = @(Split-Path -Parent $PvrTex) + $dllDirs }
  $savedPath = $env:PATH
  $env:PATH = (($dllDirs + @($env:PATH)) -join ';')
  Write-Host "== Preparing 1_00c.gro: $($prepArgs -join ' ')"
  try {
    & $pyExe @($pyArgs + @((Join-Path $here 'prepare_stock_ram_gro.py'), (Join-Path $Data '1_00c.gro'), $preparedGro) + $prepArgs)
    $prepExit = $LASTEXITCODE
  } finally {
    $env:PATH = $savedPath
  }
  if ($prepExit -ne 0) { throw "prepare_stock_ram_gro.py failed (exit code $prepExit)" }
  $preparedEnv = "PREPARED_GRO='$(ConvertTo-MsysPath $preparedGro)' "
  $preparedNote = "`r`nPrepared 1_00c.gro: $($prepArgs -join ' ')"
  if (-not $NoTrials) {
    $trials = 'brushstrips directbrushes inlinebrushbounds reuseindexeddefaults packedbitmapblur fusemodelpack batchscancounters'
    $extraOpts += @($trials -split ' ')
    $preparedNote += "`r`nSpeed trials on: $trials"
  }
}
if ($Options) {
  $extraOpts += @($Options -split '\s+' | Where-Object { $_ })
  $preparedNote += "`r`nExtra options: $Options"
}
if ($extraOpts.Count -gt 0) { $preparedEnv += "EXTRA_OPTS='$($extraOpts -join ' ')' " }
Write-Host "== Making the disc from $Data"
& $bash -lc "cd '$scriptDir' && source /opt/toolchains/dc/kos/environ.sh && ${preparedEnv}./make_disc.sh '$dataDir'"
if ($LASTEXITCODE -ne 0) { throw "make_disc.sh failed (exit code $LASTEXITCODE)" }

# the build number BuildInfo.cmake wrote for the .elf that's on the disc
$buildNumber = ''
$buildInfo = Join-Path $here 'build\buildinfo.txt'
if (Test-Path -LiteralPath $buildInfo) { $buildNumber = (Get-Content -LiteralPath $buildInfo)[0] }

if ($Nightly) {
  if (-not $buildNumber) { throw "No build number (build\buildinfo.txt): build the game first" }
  $Name = 'SSTFEDC_nightly_b' + ($buildNumber -replace '\+', 'plus')
  if ($Prepared) { $Name += '_prepared' }
}

if ($Name) {
  $out = Join-Path $DiskDir $Name
  New-Item -ItemType Directory -Force -Path $out | Out-Null
  Copy-Item -LiteralPath (Join-Path $here 'build\serioussam.cdi') -Destination (Join-Path $out "$Name.cdi") -Force
  Copy-Item -LiteralPath (Join-Path $here 'build\serioussam.elf') -Destination (Join-Path $out "$Name.elf") -Force
  $commit = git -C $here log -1 --format='%h %s (%cd)' --date=format:'%Y-%m-%d %H:%M'
  $branch = git -C $here rev-parse --abbrev-ref HEAD
  # the switches as they ended up on the disc, so a lost switch shows here
  $discOpts = Join-Path $here 'build\disc_root\DCOPTS.TXT'
  $optsNote = ''
  if (Test-Path -LiteralPath $discOpts) {
    $active = @(Get-Content -LiteralPath $discOpts | ForEach-Object { ($_ -replace '#.*', '').Trim() } | Where-Object { $_ })
    $optsNote = "`r`nDCOPTS.TXT on the disc: $($active -join ' ')"
  }
  "Build $buildNumber`r`n$branch $commit`r`nData: $Data$preparedNote$optsNote" | Out-File -LiteralPath (Join-Path $out "$Name-commit.txt") -Encoding ascii
  Write-Host "== Copied $Name.cdi and $Name.elf to $out (build $buildNumber, $branch $commit)"
}
