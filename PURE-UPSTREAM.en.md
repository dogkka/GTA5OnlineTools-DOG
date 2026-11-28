# Clean Upstream Helper Source (MIT)

This branch is the original helper source from
[sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools)
(original author CrazyZhang666 / sch-lda, MIT).

- No DOG contact details, QR codes or donation entries.
- No DOG offline/FSL/self-check/injection-animation changes.
- No bundled menu DLLs (`YimMenu.dll` / `NewBase.dll`).

## Purpose

- A clean starting point for developers who want to maintain the free helper shell.
- For the menu, use [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2) (GPL-2.0)
  or [Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu) (GPL-2.0) and follow their licenses.

## Build

Windows + Visual Studio 2022 + .NET 6 SDK (WPF).

```powershell
dotnet restore GTA5OnlineTools.sln
dotnet build GTA5OnlineTools.sln -c Release
```

License: MIT. See `LICENSE.txt`.
