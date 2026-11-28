using CommunityToolkit.Mvvm.Input;
using GTA5Core.Native;
using GTA5Inject;
using GTA5OnlineTools.Models;
using GTA5OnlineTools.Utils;
using GTA5OnlineTools.Views.ReadMe;
using GTA5OnlineTools.Windows;
using GTA5Shared.Helper;

namespace GTA5OnlineTools.Views;

/// <summary>
/// HacksView.xaml 的交互逻辑
/// </summary>
public partial class HacksView : UserControl
{
    /// <summary>
    /// 数据模型绑定
    /// </summary>
    public HacksModel HacksModel { get; set; } = new();

    private readonly YimMenu YimMenu = new();
    private readonly YimMenuV2 YimMenuV2 = new();

    private FSLWindow FSLWindow = null;

    public HacksView()
    {
        HacksModel.IsYimMenuLangZhTw = IniHelper.ReadValue("Hacks", "IsYimMenuLangZhTw").Equals("True", StringComparison.OrdinalIgnoreCase); ;

        InitializeComponent();
        MainWindow.WindowClosingEvent += MainWindow_WindowClosingEvent;
    }

    private void MainWindow_WindowClosingEvent()
    {
        IniHelper.WriteValue("Hacks", "IsYimMenuLangZhTw", $"{HacksModel.IsYimMenuLangZhTw}");
    }

    /// <summary>
    /// 点击第三方辅助开关按钮
    /// </summary>
    /// <param name="hackName"></param>
    [RelayCommand]
    private void HacksClick(string hackName)
    {
        // [DOG] 仅「内嵌版」注入按钮需要游戏进程；网络版按钮只弹离线提示
        if (hackName is "YimMenu_Local" or "YimMenu_v2")
        {
            if (!GameProcessResolver.AnyGameRunning())
            {
                var (_, _, msg) = GameProcessResolver.Resolve(hackName == "YimMenu_v2");
                NotifierHelper.Show(NotifierType.Warning, msg);
                return;
            }
        }

        switch (hackName)
        {
            case "YimMenu_Local":
                YimMenuClick_Local();
                break;
            case "YimMenu_Online":
                // [DOG 离线版] 网络版已禁用
                NotifierHelper.Show(NotifierType.Warning, "本版本已完全离线化：网络版下载已禁用，请使用【内嵌版】。");
                break;
            case "YimMenu_v2":
                YimMenu_V2_Local_Click();
                break;
            case "YimMenu_v2_Online":
                // [DOG 离线版] 网络版已禁用
                NotifierHelper.Show(NotifierType.Warning, "本版本已完全离线化：网络版下载已禁用，请使用【内嵌版】。");
                break;
        }
    }

    /// <summary>
    /// 点击第三方辅助使用说明
    /// </summary>
    /// <param name="Name"></param>
    [RelayCommand]
    private void ReadMeClick(string Name)
    {


        switch (Name)
        {
            case "YimMenu":
                ShowReadMe(YimMenu);
                break;
            case "YimMenuV2":
                ShowReadMe(YimMenuV2);
                break;
        }
    }

    [RelayCommand]
    private void HacksFuncClick(string funcName)
    {


        switch (funcName)
        {
            case "OnlineLua":
                // [DOG 离线版] 在线 Lua 下载已禁用
                NotifierHelper.Show(NotifierType.Warning, "本版本已完全离线化：在线 Lua 下载已禁用，请改用本地脚本目录。");
                break;
            case "FSLmanage":
                FSLClick();
                break;
            case "YimDL":
                // [DOG 离线版] 在线菜单下载已禁用
                NotifierHelper.Show(NotifierType.Warning, "本版本已完全离线化：在线下载已禁用，请使用内置菜单。");
                break;
            case "ntf":
                NotificationClick();
                break;
        }
    }

    /// <summary>
    /// 点击第三方辅助配置文件路径
    /// </summary>
    /// <param name="funcName"></param>
    [RelayCommand]
    private void ExtraClick(string funcName)
    {
        try
        {


            switch (funcName)
            {
                ////////////////////////////////////
                #region Yimmenu功能
                //////////////
                case "YimMenuDirectory":
                    YimMenuDirectoryClick();
                    break;
                case "YimMenuV2Directory":
                    YimMenuV2DirectoryClick();
                    break;

                case "YimMenuScriptsDirectory":
                    YimMenuScriptsDirectoryClick();
                    break;
                case "YimMenuInstallLuaPack":
                    YimMenuInstallLuaPackClick();
                    break;
                case "YimMenuV2ScriptsDirectory":
                    YimMenuV2ScriptsDirectoryClick();
                    break;
                case "YimMenuV2InstallLuaPack":
                    YimMenuV2InstallLuaPackClick();
                    break;
                case "EditYimMenuConfig":
                    EditYimMenuConfigClick();
                    break;
                case "EditYimMenuV2Config":
                    EditYimMenuV2ConfigClick();
                    break;
                case "ViewYimMenuLogger":
                    ViewYimMenuLoggerClick();
                    break;
                case "ViewYimMenuV2Logger":
                    ViewYimMenuV2LoggerClick();
                    break;
                case "ResetYimMenuConfig":
                    ResetYimMenuConfigClick();
                    break;
                case "ResetYimMenuV2Config":
                    ResetYimMenuV2ConfigClick();
                    break;
                    #endregion
            }
        }
        catch (Exception ex)
        {
            NotifierHelper.ShowException(ex);
        }
    }

    /// <summary>
    /// 显示使用说明窗口
    /// </summary>
    /// <param name="userControl"></param>
    private void ShowReadMe(UserControl userControl)
    {
        var readMeWindow = new ReadMeWindow(userControl)
        {
            Owner = MainWindow.MainWindowInstance
        };
        readMeWindow.ShowDialog();
    }

    #region 第三方辅助功能开关事件

    /// <summary>
    /// YimMenu点击事件
    /// </summary>
    /// <summary>
    /// [DOG] 注入前 gate：ProgramData 里的菜单 DLL 必须与内嵌资源哈希一致。
    /// 不一致时备份并重释；被占用/重释失败则中止注入。
    /// </summary>
    private static bool EnsureMenuReady(bool enhanced)
    {
        var resName = enhanced ? FileHelper.Res_YimMenu_YimMenu_V2 : FileHelper.Res_YimMenu_YimMenu_X;
        var destPath = enhanced ? FileHelper.File_YimMenu_DLL_V2 : FileHelper.File_YimMenu_DLL_X;
        var expected = enhanced ? FileHelper.EmbeddedEnhancedMenuSha256 : FileHelper.EmbeddedLegacyMenuSha256;

        var (ok, changed, message) = FileHelper.EnsureMenuDll(resName, destPath, expected);
        if (!ok)
        {
            LoggerHelper.Warn($"[menu-gate] {message}");
            NotifierHelper.Show(NotifierType.Error, message);
            return false;
        }

        if (changed)
            LoggerHelper.Info($"[menu-gate] {message}");

        return true;
    }

    private async void YimMenuClick_Local()
    {
        try
        {
            // 释放Yimmenu官中语言文件
            FileHelper.CreateDirectory(FileHelper.Dir_AppData_YimMenu_Translations);

            // 是否使用繁体中文
            if (HacksModel.IsYimMenuLangZhTw)
            {
                FileHelper.ExtractResFile(FileHelper.Res_YimMenu_IndexTW, FileHelper.File_YimMenu_IndexTW);
                FileHelper.ExtractResFile(FileHelper.Res_YimMenu_ZHTW, FileHelper.File_YimMenu_ZHTW);
            }
            else
            {
                FileHelper.ExtractResFile(FileHelper.Res_YimMenu_IndexCN, FileHelper.File_YimMenu_IndexCN);
                FileHelper.ExtractResFile(FileHelper.Res_YimMenu_ZHCN, FileHelper.File_YimMenu_ZHCN);
            }
        }
        catch (Exception ex)
        {
            LoggerHelper.Error($"释放Yimmenu官中语言文件失败，异常信息：{ex.Message}");
        }

        await Task.Delay(100);

        // [DOG] 自愈补齐：首次注入自动部署玩法脚本（UM V3 / 注入动画），并预写默认呼出键 F7
        try
        {
            var (ensured, ensureMessage) = FileHelper.EnsureLegacyLuaPack();
            if (ensured)
            {
                LoggerHelper.Info("传承版自动补齐：" + ensureMessage);
                NotifierHelper.Show(NotifierType.Success, ensureMessage + "\n玩法入口：菜单侧边栏「Ultimate Menu 1.73」页签");
            }
        }
        catch (Exception ex)
        {
            LoggerHelper.Warn("传承版自动补齐失败：" + ex.Message);
        }

        // 由于玩家可能只使用YimMenu，GTA5Core模块不会初始化，这里要单独处理
        Process gta5Process;
        if (Memory.GTA5ProId == 0)
        {
            var (found, proc, msg) = GameProcessResolver.Resolve(wantEnhanced: false);
            if (!found)
            {
                NotifierHelper.Show(NotifierType.Warning, msg);
                return;
            }
            gta5Process = proc;
        }
        else
        {
            gta5Process = Memory.GTA5Process;
        }

       if (!EnsureMenuReady(false))
           return;

       var result = Injector.DLLInjector(gta5Process.Id, FileHelper.File_YimMenu_DLL_X, true);
       if (result.IsSuccess)
        {
            NotifierHelper.Show(NotifierType.Success, "DOG 传承版注入成功");
            MainWindow.ShowInjectionNotice();
            _ = ConsoleWindowHelper.HideGameConsoleAfterInjectAsync(gta5Process.Id);
        }
       else
           NotifierHelper.Show(NotifierType.Error, $"DOG 传承版注入失败\n错误信息：{result.Content}");
    }
    private async void YimMenuClick_Online()
    {
        try
        {
            // 释放Yimmenu官中语言文件
            FileHelper.CreateDirectory(FileHelper.Dir_AppData_YimMenu_Translations);

            // 是否使用繁体中文
            if (HacksModel.IsYimMenuLangZhTw)
            {
                FileHelper.ExtractResFile(FileHelper.Res_YimMenu_IndexTW, FileHelper.File_YimMenu_IndexTW);
                FileHelper.ExtractResFile(FileHelper.Res_YimMenu_ZHTW, FileHelper.File_YimMenu_ZHTW);
            }
            else
            {
                FileHelper.ExtractResFile(FileHelper.Res_YimMenu_IndexCN, FileHelper.File_YimMenu_IndexCN);
                FileHelper.ExtractResFile(FileHelper.Res_YimMenu_ZHCN, FileHelper.File_YimMenu_ZHCN);
            }
        }
        catch (Exception ex)
        {
            LoggerHelper.Error($"释放Yimmenu官中语言文件失败，异常信息：{ex.Message}");
        }

        await Task.Delay(100);

        if (!File.Exists(FileHelper.File_YimMenu_DLL_V1_Online))
        {
            NotifierHelper.Show(NotifierType.Warning, "DOG 传承版在线版本不存在，请先到菜单页下载");
            return;
        }

        // 由于玩家可能只使用YimMenu，GTA5Core模块不会初始化，这里要单独处理
        Process gta5Process;
        if (Memory.GTA5ProId == 0)
        {
            var (found, proc, msg) = GameProcessResolver.Resolve(wantEnhanced: false);
            if (!found)
            {
                NotifierHelper.Show(NotifierType.Warning, msg);
                return;
            }
            gta5Process = proc;
        }
        else
        {
            gta5Process = Memory.GTA5Process;
        }

        var result = Injector.DLLInjector(gta5Process.Id, FileHelper.File_YimMenu_DLL_V1_Online, true);
        if (result.IsSuccess)
            NotifierHelper.Show(NotifierType.Success, "DOG 传承版注入成功");
        else
            NotifierHelper.Show(NotifierType.Error, $"DOG 传承版注入失败\n错误信息：{result.Content}");
    }
    private static void YimMenu_V2_Local_Click()
    {
        if (!Directory.Exists(FileHelper.Dir_AppData_YimMenu_V2))
            Directory.CreateDirectory(FileHelper.Dir_AppData_YimMenu_V2);

        if (!File.Exists(FileHelper.File_AppData_YimMenu_V2_Font))
            FileHelper.ExtractResFile(FileHelper.Res_YimMenu_YimMenu_V2_Font, FileHelper.File_AppData_YimMenu_V2_Font);


        Process gta5Process;
        if (Memory.GTA5ProId == 0)
        {
            var (found, proc, msg) = GameProcessResolver.Resolve(wantEnhanced: true);
            if (!found)
            {
                NotifierHelper.Show(NotifierType.Warning, msg);
                return;
            }
            gta5Process = proc;
        }
        else
        {
            gta5Process = Memory.GTA5Process;
        }

       if (!EnsureMenuReady(true))
           return;

       var result = Injector.DLLInjector(gta5Process.Id, FileHelper.File_YimMenu_DLL_V2, true);
       if (result.IsSuccess)
        {
            NotifierHelper.Show(NotifierType.Success, "DOG 增强版注入成功");
            MainWindow.ShowInjectionNotice();
            _ = ConsoleWindowHelper.HideGameConsoleAfterInjectAsync(gta5Process.Id);
        }
       else
           NotifierHelper.Show(NotifierType.Error, $"DOG 增强版注入失败\n错误信息：{result.Content}");
    }
    private static void YimMenu_V2_Online_Click()
    {
        if (!Directory.Exists(FileHelper.Dir_AppData_YimMenu_V2))
            Directory.CreateDirectory(FileHelper.Dir_AppData_YimMenu_V2);

        if (!File.Exists(FileHelper.File_AppData_YimMenu_V2_Font))
            FileHelper.ExtractResFile(FileHelper.Res_YimMenu_YimMenu_V2_Font, FileHelper.File_AppData_YimMenu_V2_Font);

        if (!File.Exists(FileHelper.File_YimMenu_DLL_V2_Online))
        {
            NotifierHelper.Show(NotifierType.Warning, "DOG 增强版在线版本不存在，请先到菜单页下载");
            return;
        }

        Process gta5Process;
        if (Memory.GTA5ProId == 0)
        {
            var (found, proc, msg) = GameProcessResolver.Resolve(wantEnhanced: true);
            if (!found)
            {
                NotifierHelper.Show(NotifierType.Warning, msg);
                return;
            }
            gta5Process = proc;
        }
        else
        {
            gta5Process = Memory.GTA5Process;
        }

        var result = Injector.DLLInjector(gta5Process.Id, FileHelper.File_YimMenu_DLL_V2_Online, true);
        if (result.IsSuccess)
            NotifierHelper.Show(NotifierType.Success, "YimMenu V2菜单注入成功");
        else
            NotifierHelper.Show(NotifierType.Error, $"YimMenu V2菜单注入失败\n错误信息：{result.Content}");
    }

    #endregion

    #region 其他额外功能

    /// <summary>
    /// YimMenu配置目录
    /// </summary>
    private void YimMenuDirectoryClick()
    {
        ProcessHelper.OpenDir(FileHelper.Dir_AppData_YimMenu);
    }

    /// <summary>
    /// YimMenuV2配置目录
    /// </summary>
    private void YimMenuV2DirectoryClick()
    {
        ProcessHelper.OpenDir(FileHelper.Dir_AppData_YimMenu_V2);
    }
    /// <summary>
    /// YimMenu脚本目录
    /// </summary>
    private void YimMenuScriptsDirectoryClick()
    {
        ProcessHelper.OpenDir(FileHelper.Dir_AppData_YimMenu_Scripts);
    }

    /// <summary>
    /// YimMenuV2脚本目录
    /// </summary>
    private void YimMenuV2ScriptsDirectoryClick()
    {
        ProcessHelper.OpenDir(Path.Combine(FileHelper.Dir_AppData_YimMenu_V2, "scripts"));
    }

    /// <summary>
    /// [DOG] 一键安装增强版 Lua 脚本包（内嵌 LuaPack.zip → %AppData%\YimMenuV2\scripts）
    /// </summary>
    private void YimMenuV2InstallLuaPackClick()
    {
        var scriptsDir = Path.Combine(FileHelper.Dir_AppData_YimMenu_V2, "scripts");
        var (ok, message) = FileHelper.InstallLuaPack(scriptsDir);
        NotifierHelper.Show(ok ? NotifierType.Success : NotifierType.Error, message);
    }

    /// <summary>
    /// [DOG] 一键安装传承版 Lua 脚本包（内嵌 UltimateMenu V3 → %AppData%\YimMenu\scripts）
    /// </summary>
    private void YimMenuInstallLuaPackClick()
    {
        var (ok, message) = FileHelper.InstallLegacyLuaPack();
        // [DOG] 同步补齐默认呼出键 F7 等缺失项（已有则跳过）
        var (ensured, ensureMessage) = FileHelper.EnsureLegacyLuaPack();
        if (ensured)
            message += "\n" + ensureMessage;
        NotifierHelper.Show(ok ? NotifierType.Success : NotifierType.Error, message);
    }

    /// <summary>
    /// YimMenu配置文件
    /// </summary>
    private void EditYimMenuConfigClick()
    {
        ProcessHelper.Notepad2EditTextFile(FileHelper.File_AppData_YimMenu_Settings);
    }

    /// <summary>
    /// YimMenuV2配置文件
    /// </summary>
    private void EditYimMenuV2ConfigClick()
    {
        ProcessHelper.Notepad2EditTextFile(FileHelper.File_AppData_YimMenu_V2_Settings);
    }

    /// <summary>
    /// YimMenu错误日志
    /// </summary>
    private void ViewYimMenuLoggerClick()
    {
        ProcessHelper.Notepad2EditTextFile(FileHelper.File_AppData_YimMenu_Logger);
    }

    /// <summary>
    /// YimMenuV2错误日志
    /// </summary>
    private void ViewYimMenuV2LoggerClick()
    {
        ProcessHelper.Notepad2EditTextFile(FileHelper.File_AppData_YimMenu_V2_Logger);
    }

    /// <summary>
    /// 重置YimMenu配置文件
    /// </summary>
    private void ResetYimMenuConfigClick()
    {
        if (FileHelper.IsOccupied(FileHelper.File_YimMenu_DLL) || FileHelper.IsOccupied(FileHelper.File_YimMenu_DLL_X))
        {
            NotifierHelper.Show(NotifierType.Warning, "DOG 传承版被占用，请先卸载菜单后再执行操作");
            return;
        }

        if (MessageBox.Show($"你确定要重置YimMenu配置文件吗？\n\n将清空「{FileHelper.Dir_AppData_YimMenu}」文件夹，如有重要文件请提前备份",
            "重置YimMenu配置文件", MessageBoxButton.YesNo, MessageBoxImage.Warning) == MessageBoxResult.Yes)
        {
            FileHelper.ClearDirectory(FileHelper.Dir_AppData_YimMenu);

            NotifierHelper.Show(NotifierType.Success, "重置YimMenu配置文件成功");
        }
    }

    /// <summary>
    /// 重置YimMenu配置文件
    /// </summary>
    private void ResetYimMenuV2ConfigClick()
    {
        if (FileHelper.IsOccupied(FileHelper.File_YimMenu_DLL_V2))
        {
            NotifierHelper.Show(NotifierType.Warning, "DOG 增强版被占用，请先卸载菜单后再执行操作");
            return;
        }

        if (MessageBox.Show($"你确定要重置YimMenuV2配置文件吗？\n\n将清空「{FileHelper.Dir_AppData_YimMenu_V2}」文件夹，如有重要文件请提前备份",
            "重置YimMenu配置文件", MessageBoxButton.YesNo, MessageBoxImage.Warning) == MessageBoxResult.Yes)
        {
            FileHelper.ClearDirectory(FileHelper.Dir_AppData_YimMenu_V2);

            NotifierHelper.Show(NotifierType.Success, "重置YimMenuV2配置文件成功");
        }
    }

    #endregion

    /// <summary>
    /// 打开FSL下载窗口
    /// </summary>
    private void FSLClick()
    {
        if (FSLWindow == null)
        {
            FSLWindow = new FSLWindow();
            FSLWindow.Show();
        }
        else
        {
            if (FSLWindow.IsVisible)
            {
                if (!FSLWindow.Topmost)
                {
                    FSLWindow.Topmost = true;
                    FSLWindow.Topmost = false;
                }

                FSLWindow.WindowState = WindowState.Normal;
            }
            else
            {
                FSLWindow = null;
                FSLWindow = new FSLWindow();
                FSLWindow.Show();
            }
        }
    }

    private void NotificationClick()
    {
        var NotificationWindow = new NotificationWindow
        {
            Owner = MainWindow.MainWindowInstance
        };
        NotificationWindow.ShowDialog();
    }

}
