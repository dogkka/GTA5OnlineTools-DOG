using System.Runtime.CompilerServices;
using GTA5Shared.Helper;

namespace GTA5OnlineTools.Utils;

/// <summary>
/// [DOG] 全屏水印：直接挂到每个窗口内容根 Panel，避免 AdornerLayer 渲染时机问题。
/// 只用于显示，不拦截鼠标；广告/版权文本不进入菜单 GPL 源码。
/// </summary>
public static class WatermarkService
{
    private static readonly ConditionalWeakTable<System.Windows.Window, FrameworkElement> s_overlays = new();
    private static bool s_initialized;
    private static bool s_enabled = true;
    private static bool s_strong;

    public static void Initialize()
    {
        if (s_initialized)
            return;

        s_initialized = true;

        try
        {
            var value = IniHelper.ReadValue("Dog", "Watermark");
            s_enabled = string.IsNullOrWhiteSpace(value) || value.Trim() != "0";

            var strong = IniHelper.ReadValue("Dog", "WatermarkStrong");
            s_strong = !string.IsNullOrWhiteSpace(strong) && strong.Trim() == "1";
        }
        catch
        {
            s_enabled = true;
            s_strong = false;
        }

        if (!s_enabled)
            return;

        EventManager.RegisterClassHandler(
            typeof(System.Windows.Window),
            FrameworkElement.LoadedEvent,
            new RoutedEventHandler(OnWindowLoaded));
    }

    public static bool IsStrong => s_strong;

    public static double GetOpacity(bool isDark)
    {
        if (s_strong)
            return 0.09;

        return isDark ? 0.06 : 0.045;
    }

    private static void OnWindowLoaded(object sender, RoutedEventArgs e)
    {
        if (!s_enabled || sender is not System.Windows.Window window)
            return;

        window.Dispatcher.BeginInvoke(DispatcherPriority.Loaded, new Action(() => Attach(window)));
    }

    private static void Attach(System.Windows.Window window)
    {
        if (s_overlays.TryGetValue(window, out _))
            return;

        // MetroSkin 的 SystemWindowStyle 里有一个 workArea Grid，包含标题栏 + 内容区。
        // 优先挂到这里，水印才能覆盖整个窗口而不只是内容区。
        if (window.Template?.FindName("workArea", window) is Panel workArea)
        {
            AddOverlay(window, workArea);
            return;
        }

        if (window.Content is Grid grid)
        {
            AddOverlay(window, grid);
            return;
        }

        // 根是 StackPanel/DockPanel 等：套一层 Grid，再挂水印。
        if (window.Content is Panel panel)
        {
            var host = new Grid();
            window.Content = null;
            host.Children.Add(panel);
            window.Content = host;
            AddOverlay(window, host);
            return;
        }

        // 根不是 Panel：套一层 Grid，再挂水印。
        if (window.Content is UIElement content)
        {
            var host = new Grid();
            window.Content = null;
            host.Children.Add(content);
            window.Content = host;
            AddOverlay(window, host);
            return;
        }

        LoggerHelper.Warn("水印未挂载：窗口内容根不是 Panel/UIElement。");
    }

    private static void AddOverlay(System.Windows.Window window, Panel panel)
    {
        var overlay = new WatermarkOverlay
        {
            HorizontalAlignment = HorizontalAlignment.Stretch,
            VerticalAlignment = VerticalAlignment.Stretch
        };

        Panel.SetZIndex(overlay, 10000);
        if (panel is Grid grid)
        {
            Grid.SetRowSpan(overlay, Math.Max(1, grid.RowDefinitions.Count));
            Grid.SetColumnSpan(overlay, Math.Max(1, grid.ColumnDefinitions.Count));
        }
        panel.Children.Add(overlay);
        s_overlays.Add(window, overlay);

        LoggerHelper.Info($"水印已挂载：{window.GetType().Name}（{panel.GetType().Name}）");

        window.Closed += (_, _) =>
        {
            if (!s_overlays.TryGetValue(window, out var current))
                return;

            panel.Children.Remove(current);
            s_overlays.Remove(window);
        };
    }
}
