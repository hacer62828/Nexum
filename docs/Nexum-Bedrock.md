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

A profile stores a name and a target installation folder. This allows Nexum to keep multiple folder targets and switch between them. It does **not** clone the Microsoft Store package or create isolated Bedrock worlds, settings, Marketplace data, or app-container storage. Microsoft Store Bedrock continues using its Windows-managed app data. Do not treat two profiles pointing to the same Store installation as separate save-data instances.

True isolated Bedrock instances require a supported installation format and a documented way to select separate data roots. The current manager deliberately does not copy or manipulate protected package data.

## Platform support

- **Windows:** Supports registered Microsoft Store/AppX Bedrock packages through Windows app activation, and standalone folders containing `Minecraft.Windows.exe`.
- **Linux:** Can launch a compatible native executable selected by the user. The official Windows Bedrock package is not a native Linux application.
- **macOS:** Can open a compatible `Minecraft.app` bundle selected by the user. The official Windows Bedrock package is not a native macOS application.
- **ChromeOS:** This desktop folder manager does not directly launch the Android Minecraft app. Android app integration requires a separate ChromeOS/Android bridge.

The launcher UI and saved profile list are available independently of Nexum-Java, but actual game compatibility depends on the platform and installation format.
