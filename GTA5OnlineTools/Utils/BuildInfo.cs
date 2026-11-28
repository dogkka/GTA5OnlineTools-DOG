namespace GTA5OnlineTools.Utils;

/// <summary>
/// [DOG] 免费公益版统一身份与文案。
/// 对外展示用 DisplayVersion，程序集版本仍使用纯数字（2.1.44.0），避免更新检查解析失败。
/// </summary>
public static partial class BuildInfo
{
    public const string ProductName = "GTA5 线上小助手 · DOG 免费版";
    public const string ProductNameShort = "DOG 免费版";
    public const string Channel = "Free";
    public const string DisplayVersion = "DOG-Free-2.1.44";
    public static readonly string BuildId = BuildIdValue();
    public const string WindowTitle = "GTA5 线上小助手 · DOG 免费版";

    public const string FreeNotice = "完全免费 · 禁止售卖 · 付费请找卖家退款";
    public const string WatermarkText = "DOG 二开版 · 完全免费";
    public const string InjectionNotice = "DOG 免费版 · 完全免费 · 付费请找卖家退款";
    public const string UpdateMaintenanceLine = "兼容性维护与稳定性修复";

    public const string RepoUrl = "https://github.com/dogkka/GTA5OnlineTools-DOG";
    public const string RepoOpenSourceUrl = "https://github.com/dogkka/GTA5OnlineTools-DOG/tree/open-source";
    public const string RepoToolSourceUrl = "https://github.com/dogkka/GTA5OnlineTools-DOG/tree/tool-source";
    public const string RepoThirdPartyUrl = "https://github.com/dogkka/GTA5OnlineTools-DOG/blob/main/THIRD-PARTY.md";
    public const string UpstreamToolUrl = "https://github.com/CrazyZhang666/GTA5OnlineTools";
    public const string UpstreamYimMenuV2Url = "https://github.com/YimMenu/YimMenuV2";
    public const string UpstreamLegacyUrl = "https://github.com/Mr-X-GTA/YimMenu";
    public const string BusinessUrl = "https://k9.dogbot.top/";

    private static string GetBuildDate()
    {
        try
        {
            return File.GetLastWriteTime(Environment.ProcessPath).ToString("yyyyMMdd");
        }
        catch
        {
            return DateTime.Now.ToString("yyyyMMdd");
        }
    }

    private static string BuildIdValue()
    {
        var sha = (GitShortSha ?? string.Empty).Trim();
        if (!string.IsNullOrWhiteSpace(sha) && sha != "dev")
            return $"DOGFREE-2.1.44-{sha}-{GetBuildDate()}";

        return $"DOGFREE-2.1.44-{GetBuildDate()}";
    }
}
