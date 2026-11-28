namespace GTA5OnlineTools.Models;

/// <summary>
/// [DOG] 外壳广告位配置。广告只放在自有外壳，不进入 GPL 菜单源码。
/// </summary>
public sealed class AdSlot
{
    public string Id { get; set; } = string.Empty;
    public string Title { get; set; } = string.Empty;
    public string Subtitle { get; set; } = string.Empty;
    public string ButtonText { get; set; } = string.Empty;
    public string Url { get; set; } = string.Empty;
    public bool Enabled { get; set; } = true;
    public string Frequency { get; set; } = "always";
    public DateTime? StartAt { get; set; }
    public DateTime? EndAt { get; set; }
}
