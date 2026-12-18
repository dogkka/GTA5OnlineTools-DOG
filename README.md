# GTA5 Online Helper · Reference source

English | [简体中文](README.zh-CN.md)

Based on [sch-lda/GTA5OnlineTools](https://github.com/sch-lda/GTA5OnlineTools), originally by CrazyZhang666. This reference tree is not the full DOG release source and excludes both menu DLLs. Historical DOG notes are not a file inventory.

The [MIT notice](LICENSE.txt) retains upstream placeholders and does not license every asset. See [release mapping](https://github.com/dogkka/GTA5OnlineTools-DOG/blob/main/SOURCE-CODE.md).

## Build

Windows + Visual Studio 2022 + .NET 6 SDK (WPF).

```powershell
dotnet restore GTA5OnlineTools.sln
dotnet build GTA5OnlineTools.sln -c Release
```
