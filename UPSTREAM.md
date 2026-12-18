# 上游与依赖 / Upstream projects

|来源|技术或素材|
|---|---|
|[CrazyZhang666/GTA5OnlineTools](https://github.com/CrazyZhang666/GTA5OnlineTools) → [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools)|WPF 工具基础与上游分支|
|[YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2)|增强版菜单基础|
|[legeling/YimMenuV2-zh-cn](https://github.com/legeling/YimMenuV2-zh-cn)|中文本地化参考|
|[Mr-X-GTA/YimMenu](https://github.com/Mr-X-GTA/YimMenu)|传承版菜单基础|
|[SharpDX](https://github.com/sharpdx/SharpDX)|矩阵和数学辅助代码|
|GameOverlay.NET、VirtualizingWrapPanel、WinFormLib、MetroSkin|覆盖层、虚拟化布局、窗口与界面资源|

## 构建依赖 / Build dependencies

- [增强版 cmake](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/b5ce808/cmake)：ocornut/imgui 725d185（界面）、TsudaKageyu/minhook 2b003bb（函数挂接）、Yimura/AsyncLogger 25b5ed3（日志）、WohlSoft/LuaJIT 2787896（脚本运行时）、nlohmann/json v3.12.0（配置解析）。
- [传承版 cmake](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/d5386ac/cmake)：imgui v1.90、minhook 2b003bb、AsyncLogger 6fcfd90、nlohmann/json v3.12.0；另有 asmjit/asmjit ffac9f3（机器码生成）、libcpr/cpr 1.10.5（HTTP）、Mr-X-GTA/GTAV-Classes-1 a8c08f1（类型定义）、walterschell/Lua a2e0125（脚本）、zeux/pugixml 27b6832（XML）。
- [工具项目](https://github.com/dogkka/GTA5OnlineTools-DOG/tree/5a5d808)直接包引用：CommunityToolkit.Mvvm 8.3.2、Notification.Wpf 8.0.0、gong-wpf-dragdrop 3.2.1、SharpDX.Direct2D1 4.2.0、NLog 5.3.4、RestSharp 112.0.0、Microsoft.Extensions.Caching.Memory 8.0.1、System.Net.Http 4.3.4、System.Private.Uri 4.3.2、System.Text.RegularExpressions 4.3.1。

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
