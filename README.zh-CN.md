# GTA5 线上小助手 · 纯净上游源码

[English](README.md) | [简体中文](README.zh-CN.md)

本分支是 [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools) 的纯净上游工具源码
（MIT，原作者 CrazyZhang666）。

- 不含 DOG 改造、联系方式、二维码、打赏入口
- 不含 DOG 的离线化 / FSL 安装 / 环境自检 / 注入动效
- 不含内置菜单 DLL（`YimMenu.dll` / `NewBase.dll`）

可作为干净起点。菜单请使用 [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)（GPL-2.0）
或 [Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu)（GPL-2.0），并遵守各自许可证。

## 构建

Windows + Visual Studio 2022 + .NET 6 SDK（WPF）。

```powershell
dotnet restore GTA5OnlineTools.sln
dotnet build GTA5OnlineTools.sln -c Release
```

许可证：MIT，见 [`LICENSE.txt`](LICENSE.txt)。
