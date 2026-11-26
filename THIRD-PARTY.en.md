# Third-Party Components and Licenses

[English](THIRD-PARTY.en.md) | [简体中文](THIRD-PARTY.md)

This repository publishes the **DOG Free Edition** of the helper only. It does not contain any commercial product line or closed-source core component.

## License overview

| Component | License | Upstream / source | Source included here |
|---|---|---|---|
| Clean upstream helper | MIT | [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools) (CrazyZhang666) | **Yes — `tool-source` branch** (no DOG changes) |
| DOG-modified helper | MIT | This repository | No — distributed as a release binary |
| Enhanced menu `NewBase.dll` | GPL-2.0 (YimMenuV2 derivative) | [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2) | **Yes — `open-source` branch** (with `CHANGES-VS-UPSTREAM.md`) |
| Legacy menu `YimMenu.dll` | GPL-2.0 | [Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu) | Depends on the release: if shipped, corresponding source or a written offer is provided for that release |
| FSL V6 (`WINMM.dll`) | Author-published; no public license found | [UnknownCheats 616977](https://www.unknowncheats.me/forum/grand-theft-auto-v/616977-fsl-local-gtao-saves.html) | No — author has not published source |
| Legacy Lua pack `UltimateMenu_V3_1.73_Legacy.lua` | Community script | Ultimate Menu community build | Only if shipped; see the release contents |
| `Vendor/GameOverlay`, `Vendor/VirtualizingWrapPanel`, `Vendor/WinFormLib`, `MetroSkin` | See each source header | Respective upstream projects | Yes |

## Notes

1. The clean upstream helper source is in `tool-source` (MIT). The DOG-modified helper source is not published separately; it is distributed as a release binary.
2. The Enhanced menu source is published in `open-source` under GPL-2.0, with `CHANGES-VS-UPSTREAM.md`.
3. The Legacy menu is an independent upstream line (Mr-X-GTA/YimMenu, GPL-2.0). Whether it is included depends on the release. If included, the corresponding source or a written offer is provided for that release; if not included, no Legacy binary/Lua is shipped.
4. FSL is a binary published by its author on UnknownCheats; this repository does not claim it is open source.
5. If you redistribute a release from this repository, you must comply with the licenses above, especially the GPL-2.0 source-obligation.
