# YimMenuV2 · DOG 增强版（源码分支）

> 基于 [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)（[GPL v2](LICENSE)）。开发分支不代表特定发行版。Development branch, not a verified release revision. [版本与源码 / Source map](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/main/SOURCE-CODE.md).

[English](README.md) | [简体中文](README.zh-CN.md)

本分支是 **GTA5 线上小助手 · DOG 免费版** 内置增强版菜单（`NewBase.dll`）的源码。

- 上游：[YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)（GPL-2.0）
- 基线：`39a0f22`
- 中文本地化参考：[legeling/YimMenuV2-zh-cn](https://github.com/legeling/YimMenuV2-zh-cn)
- 改动清单：[`CHANGES-VS-UPSTREAM.md`](CHANGES-VS-UPSTREAM.md)
- 传承版（Mr-X-GTA/YimMenu）与商业组件不在本分支

## 相对上游的改动

- 全量简体中文化（菜单、通知、提示、防护日志）
- DOG 功能包：载具 / 玩家 / 世界 / 体验类功能
- 常见崩溃、踢出、骚扰类脚本事件防护，带中文通知
- DOG 构建默认呼出键 `F7`，备用 `Ctrl+\`
- 跟进 `socialclub.dll` 新版本的签名兼容

## 构建

Windows + Visual Studio 2022（MSVC）+ CMake 3.20+。

依赖（Dear ImGui、MinHook、nlohmann/json、LuaJIT、AsyncLogger）由 CMake
`FetchContent` 拉取；网络受限时可按上游说明预克隆到 `_deps/` 并传入
`FETCHCONTENT_SOURCE_DIR_*`。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config RelWithDebInfo --target YimMenuV2
```

产物：`build/RelWithDebInfo/YimMenuV2.dll`。

## 许可

GPL-2.0，见 [`LICENSE`](LICENSE)。本分支是 YimMenu/YimMenuV2 的衍生物；再分发时保留上游版权与许可证声明。
