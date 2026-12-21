# Junction for Windows

点击网页链接时，Junction 会弹出浏览器选择器。工作链接用 Edge 打开，个人链接用 Chrome 打开，也可以把同一个链接交给多个浏览器。

![Junction 浏览器选择器，显示 Brave、Chrome、Edge 和 Zen](windows/resources/picker.png)

## 下载

支持 **Windows 10 22H2 和 Windows 11 x64**。程序使用 C++ 和原生 Win32 API，单文件即可运行，无需安装 .NET。

| 版本 | 适用场景 |
| --- | --- |
| [安装版 Junction-Setup-x64.exe](https://github.com/6078HITHEDAY/Junction_win/releases/latest/download/Junction-Setup-x64.exe) | 希望点击网页链接时自动弹出选择器。安装程序会为当前用户注册 Junction。 |
| [绿色版 Junction.exe](https://github.com/6078HITHEDAY/Junction_win/releases/latest/download/Junction.exe) | 双击体验选择器，或通过命令行传入链接。 |

[查看所有版本和更新记录](https://github.com/6078HITHEDAY/Junction_win/releases)

## 将 Junction 设为默认浏览器

1. 运行安装版，从开始菜单打开 **Junction**。
2. 点击 **测试链接**，确认能看到常用浏览器。
3. 关闭链接选择器，重新打开 **Junction**，点击 **打开默认应用设置**，在 Windows 设置中找到 **Junction**，将 **HTTP** 和 **HTTPS** 都分配给它。
4. 从使用系统默认浏览器的应用中点击网页链接，选择要使用的浏览器。

<img src="windows/resources/settings.png" width="416" alt="Junction 设置页，包含默认浏览器状态和测试链接按钮">

Junction 从 Windows 注册信息读取浏览器列表，使用所选浏览器的默认配置打开链接。新装浏览器后，在链接选择器的左下角菜单选择 **重新扫描**。菜单还提供浅色、深色、跟随系统和显示浏览器名称等选项。

## 操作与快捷键

| 操作 | 效果 |
| --- | --- |
| 单击图标或按 `1`–`9` | 按当前可见图标的顺序打开链接并关闭选择器 |
| 方向键，随后按 `Enter` 或空格 | 用键盘选择浏览器并打开链接 |
| `Ctrl` + 单击或鼠标中键 | 打开链接后保留选择器，方便继续选择 |
| `Ctrl+L` | 选中地址栏，编辑后按 `Enter` 刷新选择列表 |
| `Ctrl+C` | 复制链接。地址栏中有选中文本时仅复制选区 |
| `F10` / `Esc` | 打开菜单 / 关闭窗口 |

也可以在绿色版所在目录用 PowerShell 打开 HTTP 或 HTTPS 链接。用引号包住完整网址，保留查询参数和片段。

```powershell
.\Junction.exe 'https://example.org/?a=1&b=2#section'
```

## 升级与卸载

运行新版安装包即可覆盖升级。卸载前，在 Windows 默认应用设置中把 HTTP 和 HTTPS 改回常用浏览器，再从“已安装的应用”中卸载 Junction。

## 从源码构建

在 MSYS2 的 MINGW64 环境中安装 `mingw-w64-x86_64-gcc`，将 `mingw64\bin` 加入 PowerShell 的 `PATH`。生成安装包还需要 Inno Setup 6。

在仓库根目录选择一条命令执行。两种构建都会先运行浏览器检测和链接传参测试，测试机需至少注册一个可处理 HTTP 和 HTTPS 的浏览器。

```powershell
# 构建绿色版
.\windows\build.ps1

# 构建绿色版和安装包
.\windows\build.ps1 -Installer
```

- 绿色版输出到 `windows/publish/win32/Junction.exe`
- 安装包输出到 `windows/Output/Junction-Setup-x64.exe`

[Windows 源码](windows/src) · [自动构建与测试](https://github.com/6078HITHEDAY/Junction_win/actions/workflows/windows.yml)

## 致谢与许可

本项目基于 Sonny Piers 的 [Junction](https://github.com/sonnyp/Junction)，采用 [GPLv3](COPYING) 许可。

© 2021 [Sonny Piers](https://github.com/sonnyp)
