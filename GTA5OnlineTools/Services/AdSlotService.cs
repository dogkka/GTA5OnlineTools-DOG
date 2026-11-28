using GTA5OnlineTools.Models;
using GTA5OnlineTools.Utils;
using GTA5Shared.Helper;

namespace GTA5OnlineTools.Services;

/// <summary>
/// [DOG] 广告位读取与打开。v1 只启用四个位置，后续可替换为会员/活动，不改页面结构。
/// </summary>
public static class AdSlotService
{
    public static AdSlot HomeBanner { get; } = new()
    {
        Id = "home-banner",
        Title = "开BE玩线上",
        Subtitle = "完整防护 · 持续更新 · 一键部署",
        ButtonText = "了解",
        Url = BuildInfo.BusinessUrl
    };

    public static AdSlot DailyPopup { get; } = new()
    {
        Id = "daily-popup",
        Title = "开BE玩线上",
        Subtitle = "完整防护 · 持续更新 · 一键部署",
        ButtonText = "了解",
        Url = BuildInfo.BusinessUrl,
        Frequency = "daily"
    };

    public static AdSlot AboutFooter { get; } = new()
    {
        Id = "about-footer",
        Title = "开BE玩线上",
        Subtitle = "完整防护 · 持续更新 · 一键部署",
        ButtonText = "了解",
        Url = BuildInfo.BusinessUrl
    };

    public static AdSlot UpdateFooter { get; } = new()
    {
        Id = "update-footer",
        Title = "开BE玩线上",
        Subtitle = "完整防护 · 持续更新 · 一键部署",
        ButtonText = "了解",
        Url = BuildInfo.BusinessUrl
    };

    public static bool IsAvailable(AdSlot slot)
    {
        if (slot == null || !slot.Enabled || string.IsNullOrWhiteSpace(slot.Url))
            return false;

        var now = DateTime.Now;
        if (slot.StartAt.HasValue && now < slot.StartAt.Value)
            return false;
        if (slot.EndAt.HasValue && now > slot.EndAt.Value)
            return false;

        return true;
    }

    public static void Open(AdSlot slot)
    {
        if (!IsAvailable(slot))
            return;

        ProcessHelper.OpenLink(slot.Url);
    }
}
