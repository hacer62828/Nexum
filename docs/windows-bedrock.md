# Native Windows Bedrock support

Nexum has separate Java and Bedrock edition views. Java instances continue to use the existing Prism-derived instance manager. The Bedrock view detects Minecraft applications registered with Windows and launches the selected app through the Windows AppsFolder activation path.

## Portable Nexum data

```text
Nexum/
  Nexum.exe
  instances/                 # Existing Java instances
  bedrock/
    instances/               # Nexum-owned Bedrock profile metadata
    downloads/               # Staging area for supported package sources
```

The Bedrock folders are created beside Nexum.exe. They do not contain or replace Windows-managed protected game installation files.

## Current Windows integration

- Queries Windows Start Apps for registered entries whose names contain Minecraft.
- Displays the discovered application names in the Bedrock edition view.
- Launches the selected entry using `explorer.exe shell:AppsFolder/<AppUserModelID>`.
- Keeps Java and Bedrock views separate with a collapsible left edition menu.
- Provides a shortcut to the portable `bedrock/` data folder.

## Not implemented yet

- Downloading or installing Minecraft packages from third-party torrent listings.
- Installing and updating Microsoft Store / GDK packages.
- Creating truly isolated Bedrock game instances. Windows-managed Bedrock installs are shared app installations; the current `bedrock/instances` directory is reserved for future Nexum profile metadata.
- Automated tests or a Windows build. This repository change has not been compiled or run on Windows.

Android emulator setup scripts have been removed from this branch. Bedrock support here targets the native Windows app, not an Android APK.
