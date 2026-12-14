# TrafficMonitor 横条增强版

基于 [zhongyang219/TrafficMonitor](https://github.com/zhongyang219/TrafficMonitor) 的 Windows 硬件监控悬浮窗二次开发版本。

## 功能

- 单行横向布局，所有指标在独立单元格内居中。
- 显示 CPU、内存、显卡利用率、上传和下载速度。
- 显示 CPU、硬盘和显卡温度。
- 通过 PresentMon 显示游戏、视频及其他图形程序的实际帧率，单位为 Hz。
- 游戏优先使用前台进程帧率；前台进程无数据时使用其他图形进程的实际显示帧。
- 默认启用硬件监控，每秒重新设置窗口置顶，并支持鼠标穿透。
- 窗口化和无边框全屏游戏可保持置顶；真正的独占全屏需切换为无边框模式。

## 直接运行

运行 `Bin/x64/Refined/TrafficMonitor.exe`，并按提示授予管理员权限。温度监控需要管理员权限和 .NET Framework 4.7.2 或更高版本。

`Refined` 目录中的个人配置、流量历史、日志和驱动缓存不会提交到仓库，程序会在本机重新生成。

## 从源码构建

环境要求：

- Visual Studio 2026 Community 或更新版本
- “使用 C++ 的桌面开发”工作负载
- MSVC v145、对应版本的 C++ MFC（x86 和 x64）及 Windows SDK
- .NET Framework 4.7.2 开发人员工具

使用 Visual Studio 打开 `TrafficMonitor.sln`，选择 `Release|x64` 并生成。解决方案只保留最终版所需的三个项目：

- `TrafficMonitor`：主程序
- `OpenHardwareMonitorApi`：LibreHardwareMonitor 硬件数据接口
- `DisplayRefreshRate`：实时帧率插件，构建时复制 PresentMon 及许可证

## 主要改动

- `DisplayRefreshRate/`：PresentMon 子进程管理、CSV 解析、前台与全局帧率回退。
- `TrafficMonitor/skins/横向监控条/`：最终横条皮肤、居中布局和透明背景。
- `TrafficMonitor/TrafficMonitor.cpp`：默认启用硬件监控并禁用全屏自动隐藏。
- `TrafficMonitor/TrafficMonitorDlg.cpp`：持续置顶且不激活悬浮窗。

## 第三方组件与许可

- 原 TrafficMonitor 代码遵循仓库中的 `LICENSE` 和 `LICENSE_CN`，原作者为 zhongyang219。
- 硬件温度由 [LibreHardwareMonitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor) 提供。
- 帧率采集使用 [Intel PresentMon 2.6.0](https://github.com/GameTechDev/PresentMon/releases/tag/v2.6.0)，许可证位于 `DisplayRefreshRate/third_party/` 和运行目录的 `plugins/`。
