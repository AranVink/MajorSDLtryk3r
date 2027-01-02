# IMPORTANT: Spotify's terms do not allow its music in games. Use this at your own risk;
# see docs/music.md.
#
# Install and pair Spotify Soloist for "strykore.exe --soloist" (64-bit Windows).
#
# usage: powershell -ExecutionPolicy Bypass -File tools\soloist.ps1 COMMAND
#   setup      download, logo, key and pair, in that order
#   download   get the newest build from Spotify (they expire after 90 days)
#   logo       get Spotify's logo, to show with its songs
#   key        save your own Soloist API key
#   pair       log in through the Spotify app
#   status     show what is installed, and whether it runs
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [ValidateSet('setup', 'download', 'logo', 'key', 'pair', 'status')]
    [string]$Command
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'    # the progress bar slows downloads down a lot

$Dir = $env:STRYKORE_SOLOIST_DIR
if (-not $Dir) { $Dir = Join-Path $env:APPDATA 'strykore\soloist' }
$BinDir = Join-Path $Dir 'bin'
$Exe = Join-Path $BinDir 'soloist.exe'
$Data = Join-Path $Dir 'data'
$Cache = Join-Path $Dir 'cache'
$Name = 'Soloist'           # as DEVICE_NAME in src/sdl/soloist.c

function Assert-Program {
    if (-not (Test-Path -LiteralPath $Exe)) { throw 'Soloist is not installed; run the download command first.' }
}

function Assert-Stopped {
    if (Test-Path -LiteralPath $Exe) {
        $state = (& $Exe ctl status --data-dir $Data) -join "`n"
        if ($state -match 'soloist: running') { throw 'Soloist is running; quit the game first.' }
    }
}

function Assert-ExitCode([string]$What) {
    if ($LASTEXITCODE -ne 0) { throw "$What failed (exit code $LASTEXITCODE)." }
}

function Install-Soloist {
    Assert-Stopped
    New-Item -ItemType Directory -Force -Path $BinDir | Out-Null
    $tmp = Join-Path $Dir ('download.' + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $tmp | Out-Null
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $zip = Join-Path $tmp 'soloist.zip'
        Write-Host 'Downloading from Spotify...'
        Invoke-WebRequest -UseBasicParsing -OutFile $zip `
            -Uri 'https://soloist-builds.spotifycdn.com/soloist_release_windows_x86_64.zip'
        $files = Join-Path $tmp 'files'
        Expand-Archive -LiteralPath $zip -DestinationPath $files
        & (Join-Path $files 'soloist.exe') --version
        Assert-ExitCode 'The downloaded program'
        foreach ($file in 'soloist.exe', 'CHANGELOG.md', 'THIRD_PARTY_LICENSES.txt') {
            Move-Item -Force -LiteralPath (Join-Path $files $file) -Destination (Join-Path $BinDir $file)
        }
    } finally {
        Remove-Item -Recurse -Force -LiteralPath $tmp
    }
    Write-Host "Installed in $BinDir"
}

# Spotify's rules for it: https://developer.spotify.com/documentation/design
function Install-Logo {
    New-Item -ItemType Directory -Force -Path $Dir | Out-Null
    $tmp = Join-Path $Dir ('logo.' + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $tmp | Out-Null
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $zip = Join-Path $tmp 'logo.zip'
        Invoke-WebRequest -UseBasicParsing -OutFile $zip `
            -Uri 'https://developer.spotify.com/images/guidelines/design/2024-spotify-full-logo.zip'
        $files = Join-Path $tmp 'files'
        Expand-Archive -LiteralPath $zip -DestinationPath $files
        Move-Item -Force -LiteralPath (Join-Path $files 'Spotify_Full_Logo_RGB_Green.png') `
            -Destination (Join-Path $Dir 'spotify-logo.png')
    } finally {
        Remove-Item -Recurse -Force -LiteralPath $tmp
    }
    Write-Host "Saved the logo in $Dir"
}

function Save-Key {
    Assert-Program
    Assert-Stopped
    New-Item -ItemType Directory -Force -Path $Data | Out-Null
    Write-Host 'Create your own key (needs Spotify Premium): https://developer.spotify.com/dashboard/soloist'
    Write-Host "Paste it below. Soloist hides it, and keeps it in $Data"
    & $Exe setup-api-key --data-dir $Data
    Assert-ExitCode 'Saving the key'
}

function Connect-Soloist {
    Assert-Program
    Assert-Stopped
    New-Item -ItemType Directory -Force -Path $Data | Out-Null
    Write-Host "In the Spotify app, on the same network, open the device list and select ""$Name""."
    Write-Host 'If Windows Firewall asks, allow Soloist on private networks. Ctrl+C cancels.'
    & $Exe --device-name $Name --data-dir $Data --cache-dir $Cache --pair
    Assert-ExitCode 'Pairing'
    Write-Host 'Paired. Start the game with --soloist.'
}

function Show-Status {
    Assert-Program
    & $Exe --version
    & $Exe ctl status --data-dir $Data
}

switch ($Command) {
    'setup'    {
        Install-Soloist
        # The music works without it.
        try { Install-Logo } catch { Write-Warning "No logo: $_ Try again later with the logo command." }
        Save-Key
        Connect-Soloist
    }
    'download' { Install-Soloist }
    'logo'     { Install-Logo }
    'key'      { Save-Key }
    'pair'     { Connect-Soloist }
    'status'   { Show-Status }
}
exit 0
