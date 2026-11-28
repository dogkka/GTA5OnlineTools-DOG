# Third-Party Components and Licenses

English | [简体中文](THIRD-PARTY.md)

This repository publishes **GTA5 Online Tools (DOG Free Edition)** only. It does not
contain any commercial product line or closed-source core component.

## License Overview

| Component | License | Upstream / Source | Source branch in this repo |
|---|---|---|---|
| Tool application (DOG Free Edition fork) | MIT | Upstream [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools) by CrazyZhang666, modified in this repository | **Yes, `tool-source`** |
| Bundled enhanced menu `NewBase.dll` | GPL-2.0 (YimMenuV2 derivative) | [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2) | **Yes, `open-source`** |
| Legacy menu `YimMenu.dll` | GPL-2.0 | [Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu) | **Yes, `legacy-source`** |
| FSL V6 (`WINMM.dll`) | Author release, no public license found | [UnknownCheats 616977](https://www.unknowncheats.me/forum/grand-theft-auto-v/616977-fsl-local-gtao-saves.html) | No (upstream source not published) |
| Legacy Lua pack `UltimateMenu_V3_1.73_Legacy.lua` | Community script, redistributed as-is | Ultimate Menu community edition | No (not part of source branches) |
| `Vendor/GameOverlay`, `Vendor/VirtualizingWrapPanel`, `Vendor/WinFormLib`, `MetroSkin` | See headers in each directory | Respective upstreams | Yes (`tool-source`) |

## Notes

1. The three source branches map to the three distributed components: `tool-source` (tool application, MIT), `open-source` (enhanced menu, GPL-2.0), `legacy-source` (legacy menu, GPL-2.0).
2. Binary assets (menu DLLs, FSL, cache tools, Lua packs) are not part of the source branches and ship with Releases only.
3. Corresponding source for both GPL-2.0 menu components is published in the branches above. If you redistribute a Release, comply with GPL-2.0 source obligations.
4. FSL is a ready-to-use release published by its author on UnknownCheats; this repository redistributes it as-is and does not claim it is open source.
5. If you redistribute a Release from this repository, you are responsible for complying with the licenses above.
