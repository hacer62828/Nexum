# Windows Android Runtime (experimental)

Nexum's first Android-runtime bootstrap is intended for Windows x64.

## What it installs

The PowerShell setup script downloads Google's official Android command-line tools, verifies the archive SHA-256, asks the user to review and accept the Android SDK licences, then installs Android Emulator, Android Platform Tools (ADB), and an Android 15 / API 35 Google Play x86_64 system image.

It creates an AVD named NexumBedrock under the user's local Android SDK directory.

## Requirements

- Windows 10/11 x64
- Java 17 or newer on PATH (or Android Studio's bundled Java runtime added to PATH)
- CPU virtualization enabled
- Several GB of free disk space
- A graphics driver supported by Android Emulator

## Run

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\windows\setup-android-runtime.ps1
```

The script does not silently accept Google's SDK licences. The user must review and accept them interactively.

## ARM64 APK compatibility

The configured image is a Google Play x86_64 image. Google's Android Emulator documentation and issue tracker describe ARM64 app support on x86 Google Play system images, but compatibility with a particular Minecraft build still needs to be tested on the target PC.

This bootstrap only prepares Android emulation. Nexum still needs its application-side ADB integration, a user-authorized Minecraft APK source, and end-to-end testing before the Bedrock Play button can be considered complete.

## Official downloads

- Android command-line tools: https://developer.android.com/studio
- Android Emulator acceleration requirements: https://developer.android.com/studio/run/emulator-acceleration
