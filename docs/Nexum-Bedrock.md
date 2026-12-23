# Nexum-Bedrock

Nexum-Bedrock is an edition manager alongside the existing Nexum-Java interface.

## Configure an installation

1. Install Minecraft Bedrock separately through an authorized source.
2. Open **Editions → Nexum-Bedrock**.
3. Select the folder containing the installation.
4. Save the folder under the selected profile.
5. Select a profile and choose **Launch Bedrock**.

Nexum does not download, unlock, patch, or bypass the license for Minecraft. Microsoft Store installations remain registered and managed by Windows. Nexum activates the registered AppX package using its package identity; it does not attempt to copy or modify protected WindowsApps files.

## Profiles and instance isolation

On Windows, when a profile points to a registered Microsoft Store/AppX installation, Nexum maintains a separate profile data directory under its own data folder. Before launch, Nexum saves the current Windows-managed app data and stages the selected profile's data into the package's app-data folders. When Bedrock closes, Nexum saves the changed profile data and restores the original Windows-managed data.

The isolated profile data includes the app's `LocalState`, `RoamingState`, `LocalCache`, and `Settings` folders. A newly created profile is seeded from the currently installed Bedrock data on its first launch, so existing worlds are not silently discarded. Profiles are switched one at a time; Nexum refuses to start another managed profile while its profile runner is active, and Bedrock must be closed before switching.

This is a data-directory swap around the official package, not a second installed copy of Minecraft. Keep Nexum running until Bedrock has fully closed so the runner can save the active profile and restore Windows' original app data. A forced shutdown or power loss during the swap can interrupt restoration; do not manually edit the package's app-data folders while a profile session is active.

Standalone executables and app bundles do not expose the Windows Store app-data container in a standard way. Nexum can launch those installations, but currently does not claim to isolate their worlds or settings.

## Platform support

- **Windows:** Supports registered Microsoft Store/AppX Bedrock packages through Windows app activation, and standalone folders containing `Minecraft.Windows.exe`.
- **Linux:** Can launch a compatible native executable selected by the user. The official Windows Bedrock package is not a native Linux application.
- **macOS:** Can open a compatible `Minecraft.app` bundle selected by the user. The official Windows Bedrock package is not a native macOS application.
- **ChromeOS:** This desktop folder manager does not directly launch the Android Minecraft app. Android app integration requires a separate ChromeOS/Android bridge.

The launcher UI and saved profile list are available independently of Nexum-Java, but actual game compatibility depends on the platform and installation format.
