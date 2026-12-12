[CmdletBinding()]
param([string]$AvdName = "NexumBedrock")
$ErrorActionPreference = "Stop"
$NexumRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$RuntimeRoot = Join-Path $NexumRoot "runtime\android"
$SdkRoot = Join-Path $RuntimeRoot "sdk"
$env:ANDROID_SDK_ROOT = $SdkRoot
$env:ANDROID_HOME = $SdkRoot
$env:ANDROID_USER_HOME = Join-Path $RuntimeRoot "user-home"
$env:ANDROID_AVD_HOME = Join-Path $RuntimeRoot "avd"
$BundledJava = Join-Path $NexumRoot "runtime\java\bin\java.exe"
if (Test-Path $BundledJava) {
    $env:JAVA_HOME = Split-Path (Split-Path $BundledJava -Parent) -Parent
    $env:Path = (Join-Path $env:JAVA_HOME "bin") + ";" + $env:Path
}
$Emulator = Join-Path $SdkRoot "emulator\emulator.exe"
if (-not (Test-Path $Emulator)) { throw "Android Emulator is not installed. Run setup-android-runtime.ps1 first." }
$AvdConfig = Join-Path $env:ANDROID_AVD_HOME ($AvdName + ".ini")
if (-not (Test-Path $AvdConfig)) { throw "AVD '$AvdName' was not found in the portable Nexum runtime. Run setup-android-runtime.ps1 first." }
& $Emulator -avd $AvdName -no-snapshot-load
exit $LASTEXITCODE
