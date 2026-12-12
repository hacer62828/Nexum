# Portable Windows Android Runtime (experimental)

Nexum stores its Android SDK, emulator packages, Android user configuration, and virtual-device data inside the Nexum folder. The runtime can therefore live on a removable drive or be moved with the Nexum folder.

## Folder layout

```text
Nexum/
  Nexum.exe
  runtime/
    java/                 # optional bundled JDK 17+
    android/
      sdk/                # Android SDK, emulator and ADB
      user-home/          # Android user configuration and SDK licences
      avd/                # virtual-device configuration and disk images
  scripts/windows/
```

## Requirements

- Windows 10/11 x64
- CPU virtualization enabled
- Several GB of free disk space (the emulator and system image are large)
- A supported graphics driver
- Java 17 or newer. For a self-contained portable setup, place a portable JDK 17+ at `runtime/java`. Otherwise the setup script uses Java found on PATH.

## Setup

Run from PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\windows\setup-android-runtime.ps1
```

The script downloads Google's official Android command-line tools, verifies the archive SHA-256, asks the user to review and accept the Android SDK licences, then installs Android Emulator, ADB, and an Android 15 / API 35 Google Play x86_64 image. It creates the `NexumBedrock` AVD in the portable runtime folder.

## Start the emulator

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\windows\start-android-runtime.ps1
```

The launcher sets Android SDK, user-home, and AVD environment paths to locations inside Nexum before starting the emulator.

## Portability notes

Keep the entire `runtime` directory with Nexum when moving it. Do not run two copies of the same AVD at the same time. The runtime can be large, and the target drive must have enough free space. Windows emulator acceleration depends on the host PC's virtualization support.

The scripts do not silently accept Google's SDK licences. The user must review and accept them interactively.

## ARM64 APK compatibility and remaining work

The configured image is a Google Play x86_64 image. Compatibility with the user's ARM64 Minecraft APK must be tested on the target PC; this bootstrap does not guarantee that the APK will run.

This is the portable emulator foundation only. Nexum still needs application-side ADB integration, a user-authorized APK source, and end-to-end testing before the Bedrock Play button is complete.

## Official downloads

- Android command-line tools: https://developer.android.com/studio
- Android Emulator acceleration requirements: https://developer.android.com/studio/run/emulator-acceleration
