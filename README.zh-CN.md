# GTA5 线上小助手 · DOG 免费版

[English](README.md) | [简体中文](README.zh-CN.md)

基于原作者 **CrazyZhang** 的《GTA5 线上小助手》（MIT 许可）二次开发。

> 这是独立维护的社区版本，非 Rockstar Games、Take-Two Interactive 或上游项目的官方发行版。Releases 提供成品，源码范围见下文。

- 完全离线运行，只保留向本仓库 GitHub 接口查询新版本
- 内置简体中文 YimMenuV2 增强版菜单：大量增强功能、27 类脚本事件防护、中文化（2292 条翻译）
- 内置 FSL V6 hotfix 1（官方最新版），一键离线安装
- 只做必要的版本适配、维护和基础稳定性/防护改进，不把商业功能下放
- 教程式界面与《关于 / 使用说明》弹窗
- 免安装单文件 exe，已内置 .NET 运行时，换电脑直接跑

## 二次开发了什么

以下是 DOG 版的功能概览，包含上游能力和本项目的改动。

- **全量中文化**：2292 条翻译，菜单、通知、提示、防护日志全覆盖，自带中文字体
- **脚本事件防护**：27 类恶意脚本事件拦截（崩溃攻击、声音轰炸、强制传送、室内踢出等），带中文通知与防护日志
- **呼出与稳定性**：默认 `F7` 呼出（`Ctrl+\` 备用）、菜单光标钳制修复、注入成功动效、每 10 秒存活日志
- **载具**：战斗包、反制、尾焰、滑翔 / 垂直助推、生成落点防重叠
- **玩家 / 世界**：通缉管理、复制外观 / 载具、组织工具、世界与交通管理
- **娱乐整活**：火焰翅膀、扫帚飞行、头顶标签、UFO、气球车、乐高载具
- **赌场**：转盘奖品、老虎机结果、赌桌相关
- **任务 / 回收**：抢劫与每日活动相关工具
- **游戏适配**：`socialclub.dll` 2.4.0.296 起签名变化导致的 `Failed to find some patterns for Social Club` 已修（通配签名 + 可选扫描）

详见[增强版改动记录](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/open-source/CHANGES-VS-UPSTREAM.md)和[技术来源](UPSTREAM.md)。

## 下载
到 **[Releases](https://github.com/dogkka/GTA5OnlineTools-DOG/releases/latest)** 页下载最新版 exe。

更新方式：下载新的 exe 覆盖旧文件即可，配置和网上存档都不会丢。

Releases 里同时保留上一版：最新版万一有问题，可以先退回上一版用。

## 源码

[工具参考源码](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/tool-source)不是 DOG 发布版完整源码。[增强版](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/open-source)和[传承版](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/legacy-source)为菜单开发分支。查找特定版本请先看[版本与源码对照](SOURCE-CODE.md)。

## 三步使用

1. **关闭反作弊**：Rockstar 启动器 → 设置 → 我的已安装游戏 → Grand Theft Auto V Enhanced → 取消勾选 **BattlEye**
   （Steam：启动项加 `-nobattleye`；**Epic 平台**：用程序内 FSL 管理里的「无BE模式启动游戏」或生成的桌面快捷方式）
2. **装 FSL**：程序 `YimMenu` 页 → `FSL管理` → 点 **一键安装FSL（自动检测）**（自动识别 Steam / Epic 与增强版；内置 FSL V6 hotfix 1，离线安装）
3. **注入菜单**：游戏进到 **主菜单** → `YimMenu` 页 → 点 **内嵌版** → 游戏里按 `F7`（默认键，可自定义；备用 `Ctrl+\`）呼出中文菜单

## 更新检测

启动 1.5 秒后自动检查一次新版本；也可以在 **选项 → 检查更新** 或 **关于 → 检查更新** 手动检查。

检测只访问本仓库的 GitHub 接口，不碰任何第三方服务器。发现新版本只提示版本号和下载入口，不展示更新日志。

## 数据

![Stars](https://img.shields.io/github/stars/dogkka/GTA5OnlineTools-DOG?style=flat-square&label=Stars)
![Downloads](https://img.shields.io/github/downloads/dogkka/GTA5OnlineTools-DOG/total?style=flat-square&label=Downloads)
![Last commit](https://img.shields.io/github/last-commit/dogkka/GTA5OnlineTools-DOG?style=flat-square&label=Last%20update)

**下载量趋势**（每日快照累积）

![Downloads over time](assets/downloads.svg)

**Star 增长**

[![Star History Chart](https://api.star-history.com/svg?repos=dogkka/GTA5OnlineTools-DOG&type=Date)](https://star-history.com/#dogkka/GTA5OnlineTools-DOG&Date)



## 鸣谢

小助手能跑起来，靠的是下面这些人这些项目，一并致谢：

- **CrazyZhang（CrazyZhang666）** —— 《GTA5 线上小助手》原作者，工具本体 MIT 开源
- **sch-lda** —— 上游工具本体维护者（[GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools)）
- **Yimura / YimMenu 团队** —— 增强版菜单内核（[YimMenuV2](https://github.com/YimMenu/YimMenuV2)，GPL-2.0）
- **Mr-X-GTA** —— 传承版菜单内核（[YimMenu](https://github.com/Mr-X-GTA/YimMenu)，GPL-2.0；历史版本曾内置）
- **legeling** —— 中文本地化参考（[YimMenuV2-zh-cn](https://github.com/legeling/YimMenuV2-zh-cn)）
- **FSL 作者** —— FSL（`WINMM.dll`），发布在 [UnknownCheats 616977](https://www.unknowncheats.me/forum/grand-theft-auto-v/616977-fsl-local-gtao-saves.html)
- **Aure、Alice、Blue-Flag** —— 早期对小助手的贡献
- **开源依赖** —— Dear ImGui、MinHook、nlohmann/json、LuaJIT、AsyncLogger、GameOverlay.NET、VirtualizingWrapPanel、MetroSkin、WinFormLib

## 许可

[MIT](LICENSE) 不覆盖整个安装包。两套菜单采用 [GPL v2](LICENSES/GPL-2.0.txt)，字体、脚本和其他组件各有许可。见[版权范围](COPYRIGHT.md)、[第三方清单](THIRD-PARTY.md)和[贡献者](ACKNOWLEDGEMENTS.md)。
