using GTA5Shared.Helper;

namespace GTA5OnlineTools.Windows;

/// <summary>
/// [DOG] 开源许可与仓库地址：保留上游版权/许可证，避免二次开发版权风险。
/// </summary>
public partial class LicenseWindow
{
    public LicenseWindow()
    {
        InitializeComponent();
    }

    private void Hyperlink_RequestNavigate(object sender, System.Windows.Navigation.RequestNavigateEventArgs e)
    {
        ProcessHelper.OpenLink(e.Uri.OriginalString);
        e.Handled = true;
    }

    private void Button_Close_Click(object sender, RoutedEventArgs e)
    {
        Close();
    }
}
