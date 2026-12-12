<#
Tapir office update for Windows (https://archicad-api.com/downloads/#office)

Installs the newest Tapir for every user of this computer, but only when there is a new
release: run it as often as you like (Intune, a scheduled task, a login script, by hand),
it downloads nothing while the Tapir it installed is the newest. Run it as administrator:

    powershell -ExecutionPolicy Bypass -File tapir-office-update.ps1 -Versions 28,29

  -Versions 28,29   the Archicad versions to install for (default: every Archicad found)
  -Force            install the newest release again, even if it is installed

How it keeps downloads down:
  - It asks GitHub which release is the newest (the address releases/latest points to,
    which is no download) and remembers the one it installed in
    %ProgramData%\Tapir\office-update.txt.
  - While Archicad is open it waits for the next run, downloading nothing.
  - A release it could not install is tried again on the next day at the earliest,
    not on every run.
  - It downloads the release's TapirInstaller_Win_office.exe, the same installer that
    only these scripts download, so the Downloads page can count the installs they make
    (releases before it have none: then TapirInstaller_Win.exe).
Exit code 0 when Tapir is up to date or was installed, another one when not.
#>
param (
    [string[]] $Versions = @(),
    [switch] $Force
)

$ErrorActionPreference = 'Stop'
$Repo = 'ENZYME-APD/tapir-archicad-automation'
$StateDir = if ($env:TAPIR_STATE_DIR) { $env:TAPIR_STATE_DIR } else { Join-Path $env:ProgramData 'Tapir' }
$StateFile = Join-Path $StateDir 'office-update.txt'
$VersionList = ($Versions -join ',') -replace '\s', ''

if ($VersionList -and $VersionList -notmatch '^[0-9]+(,[0-9]+)*$') {
    [Console]::Error.WriteLine('-Versions takes Archicad versions such as 28,29')
    exit 2
}
$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    [Console]::Error.WriteLine('Run it as administrator.')
    exit 1
}
[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12

# The newest release: where releases/latest points to, else GitHub's API.
function Get-LatestTag {
    $location = $null
    try {
        $request = [Net.HttpWebRequest]::Create("https://github.com/$Repo/releases/latest")
        $request.Method = 'HEAD'
        $request.AllowAutoRedirect = $false
        $request.Timeout = 30000
        $response = $request.GetResponse()
        $location = $response.Headers['Location']
        $response.Close()
    } catch [Net.WebException] {
        if ($_.Exception.Response) {
            $location = $_.Exception.Response.Headers['Location']
        }
    } catch {}
    if ($location -match '/releases/tag/([0-9]+(\.[0-9]+)+)$') {
        return $Matches[1]
    }
    try {
        $release = Invoke-RestMethod -Uri "https://api.github.com/repos/$Repo/releases/latest" -UseBasicParsing -TimeoutSec 30
        if ($release.tag_name -match '^[0-9]+(\.[0-9]+)+$') {
            return $release.tag_name
        }
    } catch {}
    return $null
}

$latest = Get-LatestTag
if (-not $latest) {
    [Console]::Error.WriteLine('Could not read the newest Tapir release from GitHub; nothing downloaded. Trying again next run.')
    exit 1
}

$installed = ''
$tried = ''
if (Test-Path $StateFile) {
    foreach ($line in Get-Content $StateFile) {
        if ($line -like 'installed=*') { $installed = $line.Substring(10) }
        if ($line -like 'tried=*') { $tried = $line.Substring(6) }
    }
}
$today = Get-Date -Format 'yyyy-MM-dd'
if (-not $Force -and $installed -eq $latest) {
    Write-Output "Tapir $latest is installed already: nothing downloaded."
    exit 0
}
if (-not $Force -and $tried -eq "$latest $today") {
    Write-Output "Tapir $latest could not be installed today; it is tried again tomorrow. Nothing downloaded."
    exit 1
}
if (Get-Process -Name 'Archicad' -ErrorAction SilentlyContinue) {
    Write-Output "Archicad is open: Tapir $latest is installed on a run while it is closed. Nothing downloaded."
    exit 0
}

New-Item -ItemType Directory -Force -Path $StateDir | Out-Null
Set-Content -Path $StateFile -Value @("installed=$installed", "tried=$latest $today")

$work = Join-Path ([IO.Path]::GetTempPath()) ('TapirOfficeUpdate_' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
try {
    Write-Output "Installing Tapir $latest..."
    $installer = Join-Path $work 'TapirInstaller_Win.exe'
    try {
        $ProgressPreference = 'SilentlyContinue'
        $download = "https://github.com/$Repo/releases/download/$latest"
        try {
            Invoke-WebRequest -Uri "$download/TapirInstaller_Win_office.exe" -OutFile $installer -UseBasicParsing -TimeoutSec 600
        } catch {
            Invoke-WebRequest -Uri "$download/TapirInstaller_Win.exe" -OutFile $installer -UseBasicParsing -TimeoutSec 600
        }
    } catch {
        [Console]::Error.WriteLine("Could not download the installer of Tapir $latest; it is tried again tomorrow.")
        exit 1
    }
    $arguments = @('--console', '--allUsers')
    if ($VersionList) {
        $arguments += @('--versions', $VersionList)
    }
    $process = Start-Process -FilePath $installer -ArgumentList $arguments -Wait -PassThru -NoNewWindow
    $code = $process.ExitCode
    if ($code -eq 0) {
        Set-Content -Path $StateFile -Value "installed=$latest"
        Write-Output "Tapir $latest is installed."
    } else {
        [Console]::Error.WriteLine("The installer of Tapir $latest ended with exit code $code; it is tried again tomorrow.")
    }
    exit $code
} finally {
    Remove-Item -Recurse -Force -Path $work -ErrorAction SilentlyContinue
}
