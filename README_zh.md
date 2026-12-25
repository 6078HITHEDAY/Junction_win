# Junction for Windows

[English](README.md) · **简体中文**

[![最新版本](https://img.shields.io/github/v/release/6078HITHEDAY/Junction_win?label=Release&color=0078D4)](https://github.com/6078HITHEDAY/Junction_win/releases/latest)
[![Windows 构建与测试](https://github.com/6078HITHEDAY/Junction_win/actions/workflows/windows.yml/badge.svg?branch=main)](https://github.com/6078HITHEDAY/Junction_win/actions/workflows/windows.yml)
![Windows 10 和 11 x64](https://img.shields.io/badge/Windows-10%20%7C%2011%20x64-0078D4)
[![GPL v3](https://img.shields.io/badge/License-GPLv3-5C677D)](COPYING)

> **非官方 Windows 移植版。** 本项目是面向 Windows 的独立原生 Win32/C++ 重写版，灵感来源于 Sonny Piers 的 Linux/GNOME 项目 [Junction](https://github.com/sonnyp/Junction)（不包含 GNOME/GTK 依赖）。当前仅覆盖 **HTTP/HTTPS 网页链接的浏览器选择**，不包含上游的文件类型选择功能。Windows 相关的问题与建议请提交到[本仓库 Issues](https://github.com/6078HITHEDAY/Junction_win/issues)，不要打扰上游维护者。

**点击链接时，再决定用哪个浏览器打开。** 将 Junction 设为 Windows 默认浏览器后，从邮件、聊天或文档中点击网页链接，就能在已安装的浏览器里选一个。按住 `Ctrl` 单击，还可以用多个浏览器打开同一条链接。

![Junction 链接选择器，显示 Brave、Chrome、Edge 和 Zen](docs/picker.png)

## 下载

支持 **Windows 10 22H2 和 Windows 11（x64）**。原生 Win32 应用，无需安装 .NET。

| 版本 | 使用场景 |
| --- | --- |
| [**安装版** · Junction-Setup-x64.exe](https://github.com/6078HITHEDAY/Junction_win/releases/latest/download/Junction-Setup-x64.exe) | 让 Windows 在打开网页链接时自动弹出选择器。安装程序会为当前用户注册 Junction。 |
| [**绿色版** · Junction.exe](https://github.com/6078HITHEDAY/Junction_win/releases/latest/download/Junction.exe) | 先双击体验，或从命令行传入链接。只需一个文件。 |

> **关于 SmartScreen 提示**：个人开源项目未购买商业代码签名证书，首次运行时可能会触发 Windows SmartScreen 拦截。你可以查看公开的 [GitHub Actions 构建记录](.github/workflows/windows.yml)，或按下方步骤自行从源码构建。

[查看更新记录和历史版本](https://github.com/6078HITHEDAY/Junction_win/releases)

## 第一次使用

1. 运行安装包，从开始菜单打开 **Junction**。
2. 点击 **打开默认应用设置**，在 Windows 设置里找到 **Junction**，将 **HTTP** 和 **HTTPS** 都设为由 Junction 打开。
3. 回到 Junction，点击 **测试链接**。选择一个浏览器，确认能打开示例网页。

<img src="docs/settings.png" width="416" alt="Junction 欢迎页，显示默认浏览器状态、打开默认应用设置和测试链接按钮">

只有使用系统默认浏览器的应用才会调起 Junction。如果某个应用直接在内部打开网页，请检查它是否提供“使用系统默认浏览器”选项。

## 选择浏览器

| 操作 | 快捷键或鼠标操作 |
| --- | --- |
| 打开链接并关闭选择器 | 单击图标，或按 `1`–`9` 按当前可见图标的顺序选择 |
| 用键盘选择 | 按方向键移动焦点，再按 `Enter` 或空格打开 |
| 打开链接后继续选择 | 按住 `Ctrl` 单击，或用鼠标中键单击 |
| 编辑链接 | `Ctrl+L` 选中地址，修改后按 `Enter` 刷新列表 |
| 复制链接 | `Ctrl+C`，地址栏有选区时只复制选中的文字 |
| 打开菜单 / 关闭窗口 | `F10` / `Esc` |

**找不到刚安装的浏览器？** 在选择器左下角打开菜单，点击 **重新扫描**。Junction 根据 Windows 中的 HTTP 和 HTTPS 注册信息列出浏览器。菜单里还可以开启 **显示浏览器名称**，或切换浅色、深色和跟随系统三种外观。

### 从 PowerShell 打开链接

在绿色版所在目录执行以下命令。用单引号包住完整网址，可以保留查询参数和片段。

```powershell
.\Junction.exe 'https://example.org/?a=1&b=2#section'
```

## 升级与卸载

- **升级**：安装版直接运行新版安装包，绿色版替换 `Junction.exe` 即可。
- **卸载**：先在 Windows 默认应用设置中把 HTTP 和 HTTPS 改回常用浏览器，再从“已安装的应用”中卸载 Junction。

## 从源码构建

在 MSYS2 的 MINGW64 终端运行 `pacman -S --needed mingw-w64-x86_64-gcc`，然后将 MSYS2 的 `mingw64\bin` 目录加入 PowerShell 的 `PATH`。打包安装版还需要 Inno Setup 6。

在仓库根目录用 PowerShell 选择一条命令执行。构建会先测试浏览器检测和链接传参，测试机需要注册可处理 HTTP 和 HTTPS 的浏览器。

```powershell
# 绿色版 → windows/publish/win32/Junction.exe
.\windows\build.ps1

# 同时生成安装包 → windows/Output/Junction-Setup-x64.exe
.\windows\build.ps1 -Installer
```

[客户端源码](windows/src) · [测试](windows/Tests) · [应用资源](windows/resources) · [安装脚本](windows/Junction.iss) · [Windows CI](.github/workflows/windows.yml)

## 致谢与许可

本项目采用 [GPLv3](COPYING) 许可。

- **Windows 移植版**：© 2026 [6078HITHEDAY](https://github.com/6078HITHEDAY)
- **原项目**：基于 Sonny Piers 的 [Junction](https://github.com/sonnyp/Junction)（© 2021-2024 [Sonny Piers](https://github.com/sonnyp)，GPLv3）
- **图标设计**：Tobias Bernard（来自上游 Junction）
