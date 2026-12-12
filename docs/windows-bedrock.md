# Native Windows Bedrock support

Nexum has separate Java and Bedrock edition views. Java instances continue to use the existing Prism-derived instance manager. The Bedrock view detects Minecraft applications registered with Windows and launches the selected app through the Windows AppsFolder activation path.

## Portable Nexum data

```text
Nexum/
  Nexum.exe
  instances/                 # Existing Java instances
  minecraft-bedrock/         # Optional portable Bedrock executable folder
  bedrock/
    instances/               # Nexum-owned Bedrock profile metadata
    downloads/               # Staging area for supported package sources
```

The Bedrock folders are created beside Nexum.exe. They do not contain or replace Windows-managed protected game installation files.

## Current Windows integration

- Checks the optional `minecraft-bedrock/` folder beside Nexum.exe, including subfolders, for the known executable names `Minecraft.Windows.exe`, `MinecraftBedrock.exe`, and `Minecraft.exe`.
- Displays matching portable executables in the Bedrock edition view and launches the selected executable directly.
- Also queries Windows Start Apps for registered Minecraft UWP/MSIX entries and launches them using `explorer.exe shell:AppsFolder/<AppUserModelID>`.
- Uses the UWP activation route for registered Store apps; merely copying an unregistered UWP package into the folder does not register or activate it.
- Keeps Java and Bedrock views separate with a collapsible left edition menu.
- Provides a shortcut to the portable `bedrock/` data folder.

## Not implemented yet

- Downloading or installing Minecraft packages from third-party torrent listings.
- Installing and updating Microsoft Store / GDK packages.
- Creating truly isolated Bedrock game instances. Windows-managed Bedrock installs are shared app installations; the current `bedrock/instances` directory is reserved for future Nexum profile metadata.
- A JDK is not needed to run Bedrock. Nexum's existing Java runtime management remains for Java Edition only.
- Automated tests or a Windows build. This repository change has not been compiled or run on Windows.

Android emulator setup scripts have been removed from this branch. Bedrock support here targets the native Windows app, not an Android APK.
