[CmdletBinding()]
param(
    [string]$AvdName = "NexumBedrock"
)

# Keep the Android SDK, emulator, AVD data, and configuration beside Nexum.
# This allows the Nexum folder to be moved to another drive or PC.
$NexumRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$RuntimeRoot = Join-Path $NexumRoot "runtime\android"
$SdkRoot = Join-Path $RuntimeRoot "sdk"
$AndroidUserHome = Join-Path $RuntimeRoot "user-home"
$AvdHome = Join-Path $RuntimeRoot "avd"

$ErrorActionPreference = "Stop"
$ToolsUrl = "https://dl.google.com/android/repository/commandlinetools-win-15859902_latest.zip"
$ToolsSha256 = "90ae805d20434428bffcb699c290860f19bb5f66a67e6b330067e3de801fb04a"
$ImagePackage = "system-images;android-35;google_apis_playstore;x86_64"
$ToolsZip = Join-Path $env:TEMP "nexum-android-commandlinetools.zip"
$ToolsExtract = Join-Path $env:TEMP "nexum-android-commandlinetools"

function Invoke-SdkManager {
    param([string[]]$Arguments)
    & $script:SdkManager --sdk_root=$script:SdkRoot @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "sdkmanager failed with exit code $LASTEXITCODE"
    }
}

Write-Host "Nexum Android runtime setup" -ForegroundColor Cyan
Write-Host "Portable runtime location: $RuntimeRoot"
Write-Host "SDK location: $SdkRoot"
Write-Host "AVD data location: $AvdHome"

New-Item -ItemType Directory -Force -Path $RuntimeRoot, $AndroidUserHome, $AvdHome | Out-Null
$env:ANDROID_SDK_ROOT = $SdkRoot
$env:ANDROID_HOME = $SdkRoot
$env:ANDROID_USER_HOME = $AndroidUserHome
$env:ANDROID_AVD_HOME = $AvdHome

# Prefer a JDK/JRE bundled inside Nexum. A system Java install remains a fallback.
$BundledJava = Join-Path $NexumRoot "runtime\java\bin\java.exe"
if (Test-Path $BundledJava) {
    $env:JAVA_HOME = Split-Path (Split-Path $BundledJava -Parent) -Parent
    $env:Path = (Join-Path $env:JAVA_HOME "bin") + ";" + $env:Path
}
$Java = Get-Command java -ErrorAction SilentlyContinue
if (-not $Java) {
    throw "Java 17 or newer was not found. Place a portable JDK 17+ in runtime\java, or install a JDK 17+ and add it to PATH."
}
$JavaVersionText = (& java -version 2>&1 | Out-String)
$VersionMatch = [regex]::Match($JavaVersionText, 'version "?(?<major>\d+)')
if (-not $VersionMatch.Success -or [int]$VersionMatch.Groups["major"].Value -lt 17) {
    throw "Java 17 or newer is required. Detected: $JavaVersionText"
}

New-Item -ItemType Directory -Force -Path $SdkRoot | Out-Null
$CmdlineTools = Join-Path $SdkRoot "cmdline-tools\latest"
$SdkManager = Join-Path $CmdlineTools "bin\sdkmanager.bat"
$AvdManager = Join-Path $CmdlineTools "bin\avdmanager.bat"

if (-not (Test-Path $SdkManager)) {
    Write-Host "Downloading official Android command-line tools..."
    Invoke-WebRequest -Uri $ToolsUrl -OutFile $ToolsZip
    $ActualHash = (Get-FileHash -Path $ToolsZip -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($ActualHash -ne $ToolsSha256) {
        throw "Android command-line tools checksum mismatch. The archive was not installed."
    }

    if (Test-Path $ToolsExtract) { Remove-Item $ToolsExtract -Recurse -Force }
    Expand-Archive -Path $ToolsZip -DestinationPath $ToolsExtract -Force
    New-Item -ItemType Directory -Force -Path (Split-Path $CmdlineTools -Parent) | Out-Null
    if (Test-Path $CmdlineTools) { Remove-Item $CmdlineTools -Recurse -Force }
    Move-Item -Path (Join-Path $ToolsExtract "cmdline-tools") -Destination $CmdlineTools
}

$script:SdkManager = $SdkManager
$script:SdkRoot = $SdkRoot

Write-Host ""
Write-Host "Android SDK licences must be reviewed and accepted by the user."
& $SdkManager --sdk_root=$SdkRoot --licenses
if ($LASTEXITCODE -ne 0) {
    throw "Android SDK licence review was not completed."
}

Write-Host "Installing Android Emulator, ADB, and the Google Play x86_64 image..."
Invoke-SdkManager @("platform-tools", "emulator", $ImagePackage)

$AvdList = & $AvdManager list avd
if (($AvdList -join [Environment]::NewLine) -notmatch [regex]::Escape($AvdName)) {
    Write-Host "Creating Android Virtual Device '$AvdName'..."
    "no" | & $AvdManager create avd --force --name $AvdName --package $ImagePackage --device "pixel_6"
    if ($LASTEXITCODE -ne 0) {
        throw "Could not create the Android Virtual Device."
    }
}

Write-Host ""
Write-Host "Android runtime setup completed."
Write-Host "AVD: $AvdName"
Write-Host "SDK: $SdkRoot"
Write-Host "AVD data: $AvdHome"
Write-Host "Start it with:"
Write-Host ('  "{0}" -avd {1} -no-snapshot-load' -f (Join-Path $SdkRoot "emulator\emulator.exe"), $AvdName)
Write-Host ""
Write-Host "This prepares the emulator only. Minecraft installation and launch are handled by Nexum after the APK source is configured."
