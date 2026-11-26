# GTA5 Online Helper · DOG Free Edition

[English](README.md) | [简体中文](README.zh-CN.md)

A free, non-commercial community build based on **CrazyZhang's GTA5OnlineTools** (MIT),
maintained by **DOG**.

> **This repository = release page + source branches.**  
> Download the ready-to-run exe from Releases. Source code is split by component below.

## What it is

- Offline-first Windows helper. No third-party servers; only the GitHub Releases API is used for update checks.
- Built-in Simplified Chinese YimMenuV2 Enhanced menu, with localization and stability/feature work.
- Built-in FSL V6 hotfix 1, installed offline with one click.
- Single-file, self-contained exe. No .NET runtime installation required.
- Tutorial-style UI, About dialog, environment self-check and support bundle.

## What we changed

The upstream helper is a shell + injector with an English menu. Our work is mainly on the menu itself:

- Full Simplified Chinese localization for the menu, notifications, tooltips and protection logs.
- Script-event protection for common crash/kick/annoyance events, with Chinese notifications.
- F7 as the default menu key (fallback `Ctrl+\`), cursor-clamp fix, injection animation and periodic liveness logging.
- Vehicle, player/world, casino, heist/recovery and stability improvements.
- Compatibility fixes for newer `socialclub.dll` signature changes (wildcard signatures + optional scans).

See [`CHANGES-VS-UPSTREAM.md`](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/open-source/CHANGES-VS-UPSTREAM.md) on the `open-source` branch for the full, commit-checkable list.

## Download

Download the latest exe from **[Releases](https://github.com/dogkka/GTA5OnlineTools-DOG/releases/latest)**.

To update, replace the old exe with the new one. Configuration and online saves are preserved.

Previous releases are kept in Releases, so you can roll back if a new build causes problems.

## Source

| Branch | Content | License |
|---|---|---|
| [`open-source`](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/open-source) | Enhanced menu source (`NewBase.dll`) | GPL-2.0 |
| [`tool-source`](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/tool-source) | Clean upstream helper source (no DOG changes, no bundled menu DLL) | MIT |

Notes:

- The DOG-modified helper source is not published separately; it is distributed as a release binary. The upstream MIT source is available in `tool-source`.
- The Enhanced menu is based on [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2) (GPL-2.0). The corresponding source and change list are in `open-source` / `CHANGES-VS-UPSTREAM.md`.
- Legacy menu components, FSL, fonts and community Lua scripts have separate upstream licenses. See [THIRD-PARTY.en.md](THIRD-PARTY.en.md) and [THIRD-PARTY.md](THIRD-PARTY.md) for the exact distribution and source status of each release.

## Quick start

1. **Disable BattlEye**  
   Rockstar Launcher → Settings → My installed games → Grand Theft Auto V Enhanced → uncheck **BattlEye**.  
   Steam: add `-nobattleye` to launch options. Epic: use the "launch without BE" shortcut in FSL Management.
2. **Install FSL**  
   Open the helper → `YimMenu` page → `FSL Management` → **Install FSL (auto-detect)**.  
   The built-in FSL V6 is installed offline and supports Steam / Epic and the Enhanced edition.
3. **Inject the menu**  
   Start the game and wait for the main menu → `YimMenu` page → **Embedded version**.  
   Press `F7` in game to open the menu (fallback: `Ctrl+\`; the key can be changed in Settings → Hotkeys).

## Update check

The helper checks for a new version 1.5 seconds after startup. You can also check manually from **Options → Check for updates** or **About → Check for updates**.

Only the GitHub API of this repository is contacted. The update prompt shows the version and download entry only; it does **not** display a changelog. Manual release notes are published separately in the community group.

## Community

Use the QQ group for questions, feedback and release announcements.

Main group `472770575` and backup groups 1 and 2 are full. Please join **backup group 3: `1128353048`**.

You can also search the group number directly in mobile QQ: `+` → Add friend/group → search.

**Anti-resale notice:** this project is completely free. If someone charges you for it, you have been scammed — ask the seller for a refund. The only official release channel is the Releases page of this repository.

## Support maintenance

The software is **completely free**. Donations are optional and do not unlock any feature; downloads and updates in the group are free.

If it helped you, you can support server and maintenance costs via Afdian:

[![Afdian](https://img.shields.io/badge/Afdian-support%20maintenance-946ce6?style=flat-square)](https://afdian.com/a/k9game)

**Afdian: <https://afdian.com/a/k9game>**

## Stats

![Stars](https://img.shields.io/github/stars/dogkka/GTA5OnlineTools-DOG?style=flat-square&label=Stars)
![Downloads](https://img.shields.io/github/downloads/dogkka/GTA5OnlineTools-DOG/total?style=flat-square&label=Downloads)
![Last commit](https://img.shields.io/github/last-commit/dogkka/GTA5OnlineTools-DOG?style=flat-square&label=Last%20update)

**Downloads over time**

![Downloads over time](assets/downloads.svg)

**Star history**

[![Star History Chart](https://api.star-history.com/svg?repos=dogkka/GTA5OnlineTools-DOG&type=Date)](https://star-history.com/#dogkka/GTA5OnlineTools-DOG&Date)

## Acknowledgements

- **CrazyZhang (CrazyZhang666)** — original GTA5OnlineTools author (MIT).
- **sch-lda** — upstream helper maintainer.
- **Yimura / YimMenu team** — Enhanced menu core ([YimMenuV2](https://github.com/YimMenu/YimMenuV2), GPL-2.0).
- **Mr-X-GTA** — Legacy menu core ([YimMenu](https://github.com/Mr-X-GTA/YimMenu), GPL-2.0).
- **legeling** — Chinese localization reference.
- **FSL author** — FSL (`WINMM.dll`), published on UnknownCheats 616977.
- **Aure, Alice, Blue-Flag** — early contributions.
- **Open-source dependencies** — Dear ImGui, MinHook, nlohmann/json, LuaJIT, AsyncLogger, GameOverlay.NET, VirtualizingWrapPanel, MetroSkin, WinFormLib.

## Contributing

- Pull requests and issues are welcome.
- If you are just passing by, a Star is appreciated.

## License

- Helper tool: **MIT**. Clean upstream source is in [`tool-source`](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/tool-source); DOG-modified helper source is distributed as a release binary.
- Enhanced menu `NewBase.dll`: **GPL-2.0**. Source is in [`open-source`](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/open-source), based on [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2).
- Legacy menu, FSL, fonts and community Lua scripts: see [THIRD-PARTY.en.md](THIRD-PARTY.en.md) and [THIRD-PARTY.md](THIRD-PARTY.md). If a GPL component is shipped in a release, the corresponding source or a written offer is provided for that release.
- GPL-2.0 full text: [`LICENSES/GPL-2.0.txt`](LICENSES/GPL-2.0.txt).
