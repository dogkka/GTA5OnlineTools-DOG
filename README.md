# YimMenuV2 · DOG Enhanced Menu (Source Branch)

> 基于 [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)（[GPL v2](LICENSE)）。开发分支不代表特定发行版。Development branch, not a verified release revision. [版本与源码 / Source map](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/main/SOURCE-CODE.md).

[English](README.md) | [简体中文](README.zh-CN.md)

This branch contains the source of the Enhanced menu (`NewBase.dll`) shipped with
**GTA5 线上小助手 · DOG 免费版**.

- Upstream: [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2) (GPL-2.0)
- Baseline: `39a0f22`
- Localization reference: [legeling/YimMenuV2-zh-cn](https://github.com/legeling/YimMenuV2-zh-cn)
- Change list: [`CHANGES-VS-UPSTREAM.md`](CHANGES-VS-UPSTREAM.md)
- Legacy (Mr-X-GTA/YimMenu) and commercial components are **not** in this branch.

## What is different from upstream

- Full Simplified Chinese localization (menu, notifications, tooltips, protection logs).
- DOG feature pack: vehicle, player, world and quality-of-life features.
- Script-event protection for common crash/kick/annoyance events, with Chinese notifications.
- Default menu key `F7` in the DOG build; fallback `Ctrl+\`.
- Compatibility fixes for newer `socialclub.dll` signatures.

## Build

Windows + Visual Studio 2022 (MSVC) + CMake 3.20+.

Dependencies (Dear ImGui, MinHook, nlohmann/json, LuaJIT, AsyncLogger) are fetched by
CMake `FetchContent`. For restricted networks, clone them into `_deps/` and pass
`FETCHCONTENT_SOURCE_DIR_*` paths as described in the upstream build notes.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config RelWithDebInfo --target YimMenuV2
```

Output: `build/RelWithDebInfo/YimMenuV2.dll`.

## License

GPL-2.0. See [`LICENSE`](LICENSE). This branch is a derivative of YimMenu/YimMenuV2;
keep the upstream copyright and license notices when redistributing.
