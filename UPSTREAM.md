# 技术来源 / Upstream provenance

以下区分项目基础、源码引用和本地化参考。The helper and menus are derived from separate projects. SharpDX is credited for copied or adapted math helpers. Localization reference does not establish ownership of every translation or font.

|来源|技术或素材|证据与待补项|
|---|---|---|
|[CrazyZhang666/GTA5OnlineTools](https://github.com/CrazyZhang666/GTA5OnlineTools) → [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools)|WPF 工具基础与上游分支|依据工具 README-DOG；补实际取用提交和改动范围|
|[YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)|增强版菜单基础|CHANGES-VS-UPSTREAM.md 自述基线 39a0f22；不是发布提交|
|[legeling/YimMenuV2-zh-cn](https://github.com/legeling/YimMenuV2-zh-cn)|中文本地化参考|分别列出直接使用的译文、修改译文和独立翻译；未核实前不声称仅参考或全部原创|
|[Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu)|传承版菜单基础|核对历史 DLL 与 legacy-source 的具体对应关系|
|[SharpDX](https://github.com/sharpdx/SharpDX)|矩阵和数学辅助代码|Vendor/GameOverlay/Drawing/TransformationMatrix.cs、SharpDX/MathUtil.cs 明示原文件来源；保留 SharpDX、SlimDX 声明，区别于 NuGet 包|
|GameOverlay.NET、VirtualizingWrapPanel、WinFormLib、MetroSkin|覆盖层、虚拟化布局、窗口与界面资源|逐目录补上游 URL、取用版本、许可证原文及本地改动，不用“见各目录”代替|

增强版分支的 [README-DOG-FORK](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/b5ce808/README-DOG-FORK.md) 将运行时翻译表与 CJK 字体列为本地化参考。该说明不证明具体字体来源。DOG 的界面适配、功能调整与上游基础应分开阅读，详见[改动记录](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/b5ce808/CHANGES-VS-UPSTREAM.md)。

## 构建依赖 / Build declarations

以下来自公开开发分支，不是 EXE 解包结果。Declared versions are not proof of inclusion in a release.

- [增强版 cmake](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/b5ce808/cmake)：ocornut/imgui 725d185（界面）、TsudaKageyu/minhook 2b003bb（函数挂接）、Yimura/AsyncLogger 25b5ed3（日志）、WohlSoft/LuaJIT 2787896（脚本运行时）、nlohmann/json v3.12.0（配置解析）。
- [传承版 cmake](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/d5386ac/cmake)：imgui v1.90、minhook 2b003bb、AsyncLogger 6fcfd90、nlohmann/json v3.12.0；另有 asmjit/asmjit ffac9f3（机器码生成）、libcpr/cpr 1.10.5（HTTP）、Mr-X-GTA/GTAV-Classes-1 a8c08f1（类型定义）、walterschell/Lua a2e0125（脚本）、zeux/pugixml 27b6832（XML）。
- [工具项目](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/5a5d808)直接包引用：CommunityToolkit.Mvvm 8.3.2、Notification.Wpf 8.0.0、gong-wpf-dragdrop 3.2.1、SharpDX.Direct2D1 4.2.0、NLog 5.3.4、RestSharp 112.0.0、Microsoft.Extensions.Caching.Memory 8.0.1、System.Net.Http 4.3.4、System.Private.Uri 4.3.2、System.Text.RegularExpressions 4.3.1。用实际发版工程补齐传递依赖与自包含 .NET 运行时声明。

## 依赖仓库 / Repositories

- [ocornut/imgui](https://github.com/ocornut/imgui)
- [TsudaKageyu/minhook](https://github.com/TsudaKageyu/minhook)
- [Yimura/AsyncLogger](https://github.com/Yimura/AsyncLogger)
- [WohlSoft/LuaJIT](https://github.com/WohlSoft/LuaJIT)
- [nlohmann/json](https://github.com/nlohmann/json)
- [asmjit/asmjit](https://github.com/asmjit/asmjit)
- [libcpr/cpr](https://github.com/libcpr/cpr)
- [Mr-X-GTA/GTAV-Classes-1](https://github.com/Mr-X-GTA/GTAV-Classes-1)
- [walterschell/Lua](https://github.com/walterschell/Lua)
- [zeux/pugixml](https://github.com/zeux/pugixml)
