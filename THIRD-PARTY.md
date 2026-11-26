# 第三方组件与许可

[English](THIRD-PARTY.en.md) | 简体中文

本仓库只发布**小助手**（免费版），不包含任何商业产品线或闭源核心组件。

## 许可一览

| 组件 | 许可证 | 上游 / 来源 | 本仓库是否含源码 |
|---|---|---|---|
| 小助手工具本体（纯净上游） | MIT | [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools)（作者 CrazyZhang666） | **是，`tool-source` 分支**（不含 DOG 改造） |
| DOG 二次开发版工具（二维码/离线化/自检等） | MIT | 本仓库 | 否（只随 Release 发包） |
| 内置增强版菜单 `NewBase.dll` | GPL-2.0（YimMenuV2 衍生） | [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2) | **是，`open-source` 分支**（含汉化/优化/新增功能说明） |
| 传承版菜单 `YimMenu.dll` | GPL-2.0 | [Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu) | 视发布包而定；若分发，需提供对应源码或书面 offer |
| FSL V6（`WINMM.dll`） | 作者发布，未见公开许可证 | [UnknownCheats 616977](https://www.unknowncheats.me/forum/grand-theft-auto-v/616977-fsl-local-gtao-saves.html) | 否（作者未公开源码） |
| 传承版 Lua 包 `UltimateMenu_V3_1.73_Legacy.lua` | 社区脚本，随包分发 | Ultimate Menu 社区维护版 | 否（传承版相关文件不上传） |
| `Vendor/GameOverlay`、`Vendor/VirtualizingWrapPanel`、`Vendor/WinFormLib`、`MetroSkin` | 见各目录源码头部 | 各自上游 | 是 |

## 说明

1. 纯净上游工具本体的源码在 `tool-source` 分支（MIT）；DOG 二次开发版工具不单独公开源码。
2. 增强版菜单 `NewBase.dll` 的源码已在 `open-source` 分支公开（GPL-2.0），并附 `CHANGES-VS-UPSTREAM.md` 说明汉化/优化/新增内容。
3. 传承版 `YimMenu.dll` 为独立维护线（GPL-2.0）。是否随某个 Release 分发以该 Release 的实际内容为准；若随包分发，必须按 GPL-2.0 提供对应源码或书面 offer。
4. FSL 为作者在 UnknownCheats 发布的成品，本仓库只按原样随小助手分发，不声明其为开源软件。
5. 如果你要再分发本仓库的 Release，请自行遵守上述各组件许可证（尤其是 GPL-2.0 的源码提供义务）。
