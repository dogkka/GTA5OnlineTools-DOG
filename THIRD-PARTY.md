# 第三方组件与许可

[English](THIRD-PARTY.en.md) | 简体中文

本仓库只发布**小助手（DOG 免费版）**，不包含任何商业产品线或闭源核心组件。

## 许可一览

| 组件 | 许可证 | 上游 / 来源 | 本仓库源码分支 |
|---|---|---|---|
| 小助手工具本体（DOG 免费版改造） | MIT | 上游 [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools)（作者 CrazyZhang666），本仓库二次开发 | **是，`tool-source`** |
| 内置增强版菜单 `NewBase.dll` | GPL-2.0（YimMenuV2 衍生） | [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2) | **是，`open-source`** |
| 传承版菜单 `YimMenu.dll` | GPL-2.0 | [Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu) | **是，`legacy-source`** |
| FSL V6（`WINMM.dll`） | 作者发布，未见公开许可证 | [UnknownCheats 616977](https://www.unknowncheats.me/forum/grand-theft-auto-v/616977-fsl-local-gtao-saves.html) | 否（作者未公开源码） |
| 传承版 Lua 包 `UltimateMenu_V3_1.73_Legacy.lua` | 社区脚本，随包分发 | Ultimate Menu 社区维护版 | 否（不进入源码分支） |
| `Vendor/GameOverlay`、`Vendor/VirtualizingWrapPanel`、`Vendor/WinFormLib`、`MetroSkin` | 见各目录源码头部 | 各自上游 | 是（`tool-source`） |

## 说明

1. 三个源码分支分别对应三个分发组件：`tool-source`（小助手工具，MIT）、`open-source`（增强版菜单，GPL-2.0）、`legacy-source`（传承版菜单，GPL-2.0）。
2. 二进制资源（菜单 DLL、FSL、缓存工具、Lua 包等）不进入源码分支，只随 Release 分发。
3. 两个 GPL-2.0 菜单组件的对应源码已在上表分支公开；再分发本仓库 Release 时请遵守 GPL-2.0 的源码提供义务。
4. FSL 为作者在 UnknownCheats 发布的成品，本仓库按原样随小助手分发，不声明其为开源软件。
5. 如果你要再分发本仓库的 Release，请自行遵守上述各组件许可证。
