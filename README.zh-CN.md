# GTA5 线上小助手 · 工具参考源码

[English](README.md) | 简体中文

本分支基于 [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools)，原作者 CrazyZhang666。它不是 DOG 发布版完整源码，也不包含两套菜单 DLL。历史改造记录不是本分支文件清单。

[MIT 原文](LICENSE.txt)保留上游模板字段，不代表所有资源均按 MIT 授权。见[版本与源码](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/main/SOURCE-CODE.md)。

## 构建

Windows + Visual Studio 2022 + .NET 6 SDK（WPF）。

```powershell
dotnet restore GTA5OnlineTools.sln
dotnet build GTA5OnlineTools.sln -c Release
```
