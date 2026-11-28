# GTA5 Online Helper · Clean Upstream Source

[English](README.md) | [简体中文](README.zh-CN.md)

This branch is the clean upstream helper source from
[sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools) (MIT,
original author CrazyZhang666).

- No DOG changes, no contact QR codes, no donation entries.
- No DOG offline/FSL/self-check/injection-animation changes.
- No bundled menu DLLs (`YimMenu.dll` / `NewBase.dll`).

Use it as a clean starting point. For the menu, use
[YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2) (GPL-2.0) or
[Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu) (GPL-2.0) and follow their licenses.

## Build

Windows + Visual Studio 2022 + .NET 6 SDK (WPF).

```powershell
dotnet restore GTA5OnlineTools.sln
dotnet build GTA5OnlineTools.sln -c Release
```

License: MIT. See [`LICENSE.txt`](LICENSE.txt).
