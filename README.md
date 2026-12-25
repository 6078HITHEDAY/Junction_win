# Junction for Windows

**English** · [简体中文](README_zh.md)

[![Latest release](https://img.shields.io/github/v/release/6078HITHEDAY/Junction_win?label=Release&color=0078D4)](https://github.com/6078HITHEDAY/Junction_win/releases/latest)
[![Windows build and test](https://github.com/6078HITHEDAY/Junction_win/actions/workflows/windows.yml/badge.svg?branch=main)](https://github.com/6078HITHEDAY/Junction_win/actions/workflows/windows.yml)
![Windows 10 and 11 x64](https://img.shields.io/badge/Windows-10%20%7C%2011%20x64-0078D4)
[![GPL v3](https://img.shields.io/badge/License-GPLv3-5C677D)](COPYING)

> **Unofficial Windows port.** This is a standalone native Win32/C++ rewrite inspired by Sonny Piers's Linux/GNOME app [Junction](https://github.com/sonnyp/Junction), with no GNOME/GTK dependencies. It currently focuses strictly on **choosing a browser for HTTP/HTTPS web links** (unlike upstream Junction, it does not handle local files). Please report all Windows issues and feature requests in [this repository's Issues](https://github.com/6078HITHEDAY/Junction_win/issues) rather than upstream.

**Decide which browser opens a link when you click it.** Set Junction as your default browser on Windows and pick from your installed browsers whenever you open a link from email, chat, or documents. Hold `Ctrl` while clicking to open the same link in multiple browsers.

![Junction link picker showing Brave, Chrome, Edge, and Zen](docs/picker.png)

## Download

Supports **Windows 10 22H2 and Windows 11 (x64)**. Native Win32 app — no .NET runtime required.

| Edition | Best for |
| --- | --- |
| [**Installer** · Junction-Setup-x64.exe](https://github.com/6078HITHEDAY/Junction_win/releases/latest/download/Junction-Setup-x64.exe) | Automatically opening the picker whenever Windows launches a web link. Registers Junction for the current user. |
| [**Portable** · Junction.exe](https://github.com/6078HITHEDAY/Junction_win/releases/latest/download/Junction.exe) | Trying it out or passing links from the command line. Single standalone executable. |

> **SmartScreen note:** Because this is an independent open-source project without a commercial code-signing certificate, Windows SmartScreen may show a warning on first run. You can inspect the public [GitHub Actions build workflow](.github/workflows/windows.yml) or build it from source below.

[View release notes and older versions](https://github.com/6078HITHEDAY/Junction_win/releases)

## First-time setup

1. Run the installer and open **Junction** from the Start menu.
2. Click **Open Default apps**, find **Junction** in Windows Settings, and assign both **HTTP** and **HTTPS** to it.
3. Return to Junction and click **Try a link**. Pick a browser to confirm the sample page opens.

<img src="docs/settings.png" width="416" alt="Junction welcome window showing default browser status, Open Default apps button, and Try a link button">

Only apps that respect the system default browser will invoke Junction. If an app opens links internally, check whether it has a setting to use the system default browser.

## Choosing a browser

| Action | Shortcut or mouse input |
| --- | --- |
| Open the link and close the picker | Click an icon, or press `1`–`9` in the visible order |
| Select with keyboard | Move focus with arrow keys, then press `Enter` or `Space` |
| Keep the picker open after launching | `Ctrl`+click or middle-click |
| Edit the link | `Ctrl+L` to focus the address bar, then `Enter` to refresh |
| Copy the link | `Ctrl+C` (copies only the selection when text is selected) |
| Open menu / close window | `F10` / `Esc` |

**Missing a newly installed browser?** Open the menu in the bottom-left corner of the picker and click **Scan again**. Junction discovers browsers from Windows HTTP and HTTPS registrations. From the same menu you can also toggle **Show browser names** and switch between **Light**, **Dark**, and **System** themes.

### Open a link from PowerShell

Run the following command in the directory containing the portable executable. Wrapping the full URL in single quotes preserves query strings and fragments.

```powershell
.\Junction.exe 'https://example.org/?a=1&b=2#section'
```

## Upgrading and uninstalling

- **Upgrade:** Run the newer installer directly, or replace `Junction.exe` for the portable edition.
- **Uninstall:** First switch **HTTP** and **HTTPS** back to your preferred browser in Windows Default apps, then uninstall Junction from **Installed apps**.

## Building from source

In an MSYS2 MINGW64 terminal, run `pacman -S --needed mingw-w64-x86_64-gcc`, then add MSYS2's `mingw64\bin` directory to PowerShell's `PATH`. Building the installer also requires Inno Setup 6.

Run one of the commands below from the repository root in PowerShell. The build runs browser-discovery and URL-passing tests first, so the machine needs at least one registered HTTP/HTTPS browser.

```powershell
# Portable → windows/publish/win32/Junction.exe
.\windows\build.ps1

# Also build installer → windows/Output/Junction-Setup-x64.exe
.\windows\build.ps1 -Installer
```

[Client source](windows/src) · [Tests](windows/Tests) · [Resources](windows/resources) · [Installer script](windows/Junction.iss) · [Windows CI](.github/workflows/windows.yml)

## Credits and License

Licensed under [GPLv3](COPYING).

- **Windows port:** © 2026 [6078HITHEDAY](https://github.com/6078HITHEDAY)
- **Original project:** Based on [Junction](https://github.com/sonnyp/Junction) (© 2021-2024 [Sonny Piers](https://github.com/sonnyp), GPLv3)
- **Icon design:** Tobias Bernard (from upstream Junction)
