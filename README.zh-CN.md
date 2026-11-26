# GTA5 线上小助手 · DOG 免费版

[English](README.md) | [简体中文](README.zh-CN.md)

基于原作者 **CrazyZhang** 的《GTA5 线上小助手》（MIT 许可）二次开发，作者：**DOG**。

> **本仓库 = 发布页 + 源码分支**：Releases 放成品，源码按组件分别开源（见下方「源码」章节）。

> **想开 BattlEye 畅玩线上？** 用我们的另一款产品：[开BE玩线上](https://k9.dogbot.top/) · 一份会员通用，不按版本分开收费。

> **二次开发改动**：[点这里看完整清单](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/open-source/CHANGES-VS-UPSTREAM.md) —— 相对上游 YimMenuV2 做了哪些汉化、优化和新增功能，逐条可核对。

- 完全离线运行，只保留向本仓库 GitHub 接口查询新版本
- 内置简体中文 YimMenuV2 增强版菜单：大量增强功能、27 类脚本事件防护、中文化（2292 条翻译）
- 内置 FSL V6 hotfix 1（官方最新版），一键离线安装
- 只做必要的版本适配、维护和基础稳定性/防护改进，不把商业功能下放
- 教程式界面与《关于 / 使用说明》弹窗
- 免安装单文件 exe，已内置 .NET 运行时，换电脑直接跑

## 二次开发了什么

原版小助手只是“壳 + 注入器”，菜单是上游英文原版。我们做的是**菜单本体**的二次开发：

- **全量中文化**：2292 条翻译，菜单、通知、提示、防护日志全覆盖，自带中文字体
- **脚本事件防护**：27 类恶意脚本事件拦截（崩溃攻击、声音轰炸、强制传送、室内踢出等），带中文通知与防护日志
- **呼出与稳定性**：默认 `F7` 呼出（`Ctrl+\` 备用）、菜单光标钳制修复、注入成功动效、每 10 秒存活日志
- **载具**：战斗包、反制、尾焰、滑翔 / 垂直助推、生成落点防重叠
- **玩家 / 世界**：通缉管理、复制外观 / 载具、组织工具、世界与交通管理
- **娱乐整活**：火焰翅膀、扫帚飞行、头顶标签、UFO、气球车、乐高载具
- **赌场**：转盘奖品、老虎机结果、赌桌相关
- **任务 / 回收**：抢劫与每日活动相关工具
- **游戏适配**：`socialclub.dll` 2.4.0.296 起签名变化导致的 `Failed to find some patterns for Social Club` 已修（通配签名 + 可选扫描）

**以上每一条都能核对**：完整清单和对应提交见 [CHANGES-VS-UPSTREAM.md](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/open-source/CHANGES-VS-UPSTREAM.md)（`open-source` 分支），上游原版是 [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)。

## 下载
到 **[Releases](https://github.com/dogkka/GTA5OnlineTools-DOG/releases/latest)** 页下载最新版 exe。

更新方式：下载新的 exe 覆盖旧文件即可，配置和网上存档都不会丢。

Releases 里同时保留上一版：最新版万一有问题，可以先退回上一版用。

## 源码

本仓库发布免费版。增强版菜单源码在 `open-source`；传承版按发布包决定分发方式，源码/提供方式见 `THIRD-PARTY.md`。

| 分支 | 内容 | 许可证 | 说明 |
|---|---|---|---|
| [`open-source`](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/open-source) | **增强版菜单源码**（`NewBase.dll`） | GPL-2.0 | 基于 [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)；中文化（2292 条）、防护/功能增强，改动清单见分支内 `CHANGES-VS-UPSTREAM.md` |
| [`tool-source`](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/tool-source) | **纯净上游工具本体** | MIT | 来自 [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools)，**不含 DOG 改造**、不含任何菜单 DLL；适合开发者做干净起点 |

说明：

- **DOG 二次开发版工具**为确保页面干净，（二维码、离线化、FSL 安装、环境自检等）已剔除源代码，只随 Release 发包。
- 本仓库只跟随**小助手自身的版本适配**与**上游作者的更新**，不包含其它产品线组件。
- 第三方组件与许可证明细见 [THIRD-PARTY.md](THIRD-PARTY.md)。

## 三步使用

1. **关闭反作弊**：Rockstar 启动器 → 设置 → 我的已安装游戏 → Grand Theft Auto V Enhanced → 取消勾选 **BattlEye**
   （Steam：启动项加 `-nobattleye`；**Epic 平台**：用程序内 FSL 管理里的「无BE模式启动游戏」或生成的桌面快捷方式）
2. **装 FSL**：程序 `YimMenu` 页 → `FSL管理` → 点 **一键安装FSL（自动检测）**（自动识别 Steam / Epic 与增强版；内置 FSL V6 hotfix 1，离线安装）
3. **注入菜单**：游戏进到 **主菜单** → `YimMenu` 页 → 点 **内嵌版** → 游戏里按 `F7`（默认键，可自定义；备用 `Ctrl+\`）呼出中文菜单

## 更新检测

启动 1.5 秒后自动检查一次新版本；也可以在 **选项 → 检查更新** 或 **关于 → 检查更新** 手动检查。

检测只访问本仓库的 GitHub 接口，不碰任何第三方服务器。发现新版本只提示版本号和下载入口，不展示更新日志；更新日志由作者手动发群。

## 交流反馈

使用问题、反馈建议、更新通知都在群里；**主群、备用 1 群、备用 2 群均已满员，请直接加「备用 3 群」**：

<table>
  <tr>
    <th align="center">主群（已满）</th>
    <th align="center">备用 1 群（已满）</th>
    <th align="center">备用 2 群（已满）</th>
    <th align="center">备用 3 群（新群 · 推荐加入）</th>
  </tr>
  <tr>
    <td align="center"><b>472770575</b><br /><img src="qq-group.jpg" alt="主群二维码" width="200" /></td>
    <td align="center"><b>1121769473</b><br /><img src="qq-group-backup.jpg" alt="备用 1 群二维码" width="200" /></td>
    <td align="center"><b>1129626000</b><br /><img src="qq-group-2.jpg" alt="备用 2 群二维码" width="200" /></td>
    <td align="center"><b>1128353048</b><br /><img src="qq-group-3.png" alt="备用 3 群二维码" width="200" /></td>
  </tr>
</table>

（群进满速度很快；也可以直接用群号搜索加群，已满的群无需尝试。）

**防诈骗提醒**：本项目完全免费、公益性质。如果你遇到收费，那就是被骗了，请务必联系卖软件给你的那个人退款；二改官方发布渠道只有本仓库的 Releases 页面。

## 支持维护

软件**完全免费**，不赞助也能用全部功能；群内下载和更新都不收费。

如果它帮到了你，欢迎通过爱发电支持服务器与后续维护：

[![爱发电](https://img.shields.io/badge/%E7%88%B1%E5%8F%91%E7%94%B5-%E6%94%AF%E6%8C%81%E7%BB%B4%E6%8A%A4-946ce6?style=flat-square)](https://afdian.com/a/k9game)

**爱发电主页：<https://afdian.com/a/k9game>**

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

- 小助手工具本体：**MIT License**。纯净上游源码（不含 DOG 改造）已放在
  [`tool-source`](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/tool-source) 分支；
  DOG 二次开发版：为确保页面干净，（二维码、离线化、FSL 安装、环境自检等）已剔除源代码，只随 Release 发包。
- 内置的增强版菜单（`NewBase.dll`）：**GPL-2.0**，源码已开源，见
  [`open-source`](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/open-source) 分支
  （基于 [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)，汉化/优化/新增功能见该分支 `CHANGES-VS-UPSTREAM.md`）。
- 传承版 YimMenu DLL：基于 [Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu)（GPL-2.0）；是否随包分发以 Release 实际内容为准，若分发则按 GPL-2.0 提供对应源码或书面 offer。
- 内置 FSL V6 hotfix 1：来自 UnknownCheats 帖子 616977（作者发布，未见公开源码）。

完整的第三方组件、许可证与源码状态见 **[THIRD-PARTY.md](THIRD-PARTY.md)**；GPL-2.0 全文见 [`LICENSES/GPL-2.0.txt`](LICENSES/GPL-2.0.txt)。

> 每个 Release 的第三方组件、许可证和源码状态以 `THIRD-PARTY.md` 为准。
