# Nexum Android Preview

This is a small, view-only Android companion used to inspect the current Nexum desktop launcher's visual direction on a phone.

- It bundles the same `nexum-world.jpg` background from `launcher/resources/backgrounds/`.
- The layout follows the sidebar, navigation, instance cards, and action bar in `launcher/ui/MainWindow.cpp` and `launcher/ui/instanceview/InstanceDelegate.cpp`.
- Example instances are display placeholders. The app does not read launcher data, sign into accounts, download game files, or launch Minecraft.
- No network permission is requested. The preview page and wallpaper are packaged locally.

## Build

The GitHub Actions workflow `.github/workflows/android-preview.yml` builds a debug APK and publishes it as the `Nexum-Android-Preview` workflow artifact.

For a local build with JDK 17, Android SDK platform 37, and Gradle 9.6:

```sh
mkdir -p app/src/main/assets
cp ../../launcher/resources/backgrounds/nexum-world.jpg app/src/main/assets/nexum-world.jpg
gradle --no-daemon :app:assembleDebug
```

The APK output is `app/build/outputs/apk/debug/app-debug.apk`.
