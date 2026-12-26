<!-- =============================================================================
NEXUSWAVE-HMI-LOCAL
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-HMI-LOCAL banner" width="100%">
</p>

# NEXUSWAVE-HMI-LOCAL

<p align="center">
  <a href="README.md">English</a> |
  <a href="README_spa.md">Español</a> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <b>简体中文</b> |
  <a href="README_por.md">Português</a>
</p>

### 本地操作触摸屏

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.9-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**当前状态：** 版本 0.0.9。在测试台上，写入 7 英寸 ESP32-P4 屏幕的固件能启动并显示页面。没有连接任何发射机或节点，因此屏幕上的数值都不来自无线电设备；其余部分通过 PC 测试和屏幕模拟器验证。

| | |
|---|---|
| 测试 | 26 (`ctest`, `unittest`) |

## 概述

NEXUSWAVE 是用于生成、处理、分发、监测和控制模拟调频广播的模块化平台，由节点、子系统和工具组成。它处理 MPX 基带信号，不产生也不放大射频。

放在设备旁的小型触摸屏，用于查看状态和操作。它不是关键控制器。它有面向 7 英寸 ESP32-P4 开发板的首版固件：音频链状态、音频、MPX、RDS、发射机、告警与历史以及系统页面；设置（八种语言、主题、Wi-Fi 与有线网络、服务器）；以及来自 GitHub 或发送到屏幕的软件包的签名更新，两者默认关闭。操作员操作（登录、确认告警、识别或重启节点、启动或停止发射，每项需触摸两次）在启用前处于关闭状态；未启用时屏幕只读取数据。已通过 PC 测试、屏幕模拟器和编译验证；尚未对接真实发射机试用。 屏幕还可以修改节点的 RDS 实时文本和发射机的功率时间表；每个编辑器都有独立开关，出厂开启，并需要启用操作员操作（出厂关闭）以及管理员或技术员账户。时间表与 NEXUSWAVE-SERVER 中一样只是仿真，不会有任何内容到达节点；仅在 PC 上用屏幕模拟器和测试验证过，未在电路板上试过。

## 界面截图

<p align="center">
  <img src="docs/screenshots/screen-status.png" alt="音频链状态。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>音频链状态。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-graph.png" alt="状态页面节点下方的最近一分钟音频电平。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>状态页面节点下方的最近一分钟音频电平。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-audio.png" alt="各节点的音频。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>各节点的音频。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-mpx.png" alt="MPX 页面。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>MPX 页面。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds.png" alt="各节点的 RDS。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>各节点的 RDS。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-rds-edit.png" alt="在屏幕上编辑实时 RDS 文本（虚构数据）。" width="60%">
</p>

<p align="center"><em>在屏幕上编辑实时 RDS 文本（虚构数据）。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-warnings.png" alt="屏幕上的紧急警报及其开关。数据为虚构，尚未用任何接收机测试。" width="60%">
</p>

<p align="center"><em>屏幕上的紧急警报及其开关。数据为虚构，尚未用任何接收机测试。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter.png" alt="启用操作员操作后的发射机命令。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>启用操作员操作后的发射机命令。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-transmitter-confirm.png" alt="请求开启射频的第二次触摸。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>请求开启射频的第二次触摸。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-alarms.png" alt="告警与历史。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>告警与历史。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-operator.png" alt="操作员登录。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>操作员登录。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-system.png" alt="屏幕与服务器信息。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>屏幕与服务器信息。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-theme.png" alt="主题和亮度。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>主题和亮度。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-network.png" alt="有线与 Wi-Fi 网络。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>有线与 Wi-Fi 网络。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-server.png" alt="服务器设置。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>服务器设置。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-updates-open.png" alt="更新页面，已接收的软件包等待安装。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>更新页面，已接收的软件包等待安装。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-about.png" alt="关于。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>关于。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/screen-status-dark.png" alt="深色主题“Deep blue”下的状态页面（屏幕默认白、银、蓝配色）。由屏幕模拟器用虚构数据绘制，并非电路板照片。" width="60%">
</p>

<p align="center"><em>深色主题“Deep blue”下的状态页面（屏幕默认白、银、蓝配色）。由屏幕模拟器用虚构数据绘制，并非电路板照片。</em></p>

<p align="center">
  <img src="docs/screenshots/hmi-panel.png" alt="在浏览器中打开的静态面板页面。它只是骨架：没有数据进入，固件也尚未提供该页面。" width="50%">
</p>

<p align="center"><em>在浏览器中打开的静态面板页面。它只是骨架：没有数据进入，固件也尚未提供该页面。</em></p>

## 项目状态

🟢 已完成并验证 · 🟡 可用但有已知限制 · 🟠 部分完成或未验证 · 🔴 未完成

| 领域 | 状态 | 含义 |
|---|---|---|
| 软件 | 🟠 | 部分已编写：首批部分已有，其余计划功能尚未编写。 |
| 测试 | 🟠 | 在 PC 上使用构造数据的自动化测试；未使用真实设备。 |
| 硬件 | 🟠 | 测试台上已确认：固件在屏幕上启动并显示页面。未连接任何无线电设备。 |
| 文档 | 🟠 | 八种语言的 README 和初步说明，将随代码扩充。 |

## 计划范围

- 本地状态界面
- 需确认的操作员动作
- 没有控制台时仍可工作

## 架构

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-HMI-LOCAL - 架构" width="100%">
</p>

主要组成部分: Screen model, Operator actions.

## 仓库结构

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-HMI-LOCAL - 仓库结构" width="100%">
</p>

## 快速开始

克隆仓库后运行检查和测试（需要 Python 3.11 或更高版本；其他工具取决于仓库所用语言）：

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL.git
cd NEXUSWAVE-HMI-LOCAL
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## 基本规则

- 只有上述状态中写明的内容在测试台的真实硬件上确认过；其余均来自文档、测试或模拟器。
- 关键保护由物理电路或独立控制器实现，任何角色或命令都不能取代；每个节点保持本地自治。
- 台架试验请使用假负载或不接射频级，并遵守所在国家的法律。

## 相关仓库

**NEXUSWAVE** 由相互独立的仓库组成。每个仓库有自己的版本、测试和 README，完整列表如下：

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - NEXUSWAVE 的文档、品牌与 README 生成器
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - NEXUSWAVE 的共享契约、模型与模式
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - NEXUSWAVE 带版本的 HTTP、WebSocket 与 MQTT 契约
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - NEXUSWAVE API 的客户端库
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - NEXUSWAVE 的模拟器、一致性向量与测试台
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - 可复用的 DSP 算法与 MPX、RDS 引擎
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - NEXUSWAVE 节点的通用嵌入式软件
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP 音频到立体声 MPX 与 RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - RDS 生成节点
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - 音频处理与音源冗余节点
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - 音频、MPX 与 RDS 监测分析节点
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - 发射机遥测、告警与授权控制
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - NEXUSWAVE 的 API 服务器
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - 传输、发现与安全通信
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - 服务器的遥测与告警服务
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - 共享网页组件与设计规则
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - NEXUSWAVE 网页控制台
* **NEXUSWAVE-HMI-LOCAL** (本仓库) - 本地操作触摸屏
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - 电子、结构与模拟 MPX 链路
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - 测试、诊断与维护工具
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - 在计算机上安装和更新 NEXUSWAVE
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Android 远程操作与监控
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - 在 iPhone 上远程操作和监控
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Wear OS 手表上的状态与告警

## 👤 作者

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 许可证

GPL-3.0-or-later。见 [LICENSE](LICENSE)。复用第三方代码前请检查其许可证。
