using System.Globalization;
using System.Windows.Media;

namespace GTA5OnlineTools.Utils;

/// <summary>
/// [DOG] 直接插入窗口根 Panel 的水印层，避免依赖 AdornerLayer 的渲染时机。
/// </summary>
public sealed class WatermarkOverlay : FrameworkElement
{
    private FormattedText _tile;
    private FormattedText _corner;
    private double _lastWidth = -1;
    private double _lastHeight = -1;
    private double _lastPixelsPerDip = -1;
    private bool _lastDark;

    public WatermarkOverlay()
    {
        IsHitTestVisible = false;
        SnapsToDevicePixels = true;
    }

    protected override void OnRender(DrawingContext drawingContext)
    {
        var size = RenderSize;
        if (size.Width <= 0 || size.Height <= 0)
            return;

        var dpi = VisualTreeHelper.GetDpi(this);
        var isDark = IsDarkBackground();
        if (_tile == null || _corner == null ||
            Math.Abs(size.Width - _lastWidth) > 0.5 ||
            Math.Abs(size.Height - _lastHeight) > 0.5 ||
            Math.Abs(dpi.PixelsPerDip - _lastPixelsPerDip) > 0.001 ||
            isDark != _lastDark)
        {
            BuildVisuals(dpi.PixelsPerDip, isDark);
            _lastWidth = size.Width;
            _lastHeight = size.Height;
            _lastPixelsPerDip = dpi.PixelsPerDip;
            _lastDark = isDark;
        }

        drawingContext.PushClip(new RectangleGeometry(new Rect(size)));

        drawingContext.PushOpacity(WatermarkService.GetOpacity(isDark));
        drawingContext.PushTransform(new RotateTransform(-22, size.Width * 0.5, size.Height * 0.5));

        var tileWidth = Math.Max(180, _tile.Width);
        var tileHeight = Math.Max(90, _tile.Height + 50);
        for (var y = -size.Height; y < size.Height * 2; y += tileHeight)
        {
            for (var x = -size.Width; x < size.Width * 2; x += tileWidth + 60)
                drawingContext.DrawText(_tile, new Point(x, y));
        }

        drawingContext.Pop();
        drawingContext.Pop();

        drawingContext.PushOpacity(0.35);
        drawingContext.DrawText(
            _corner,
            new Point(
                Math.Max(8, size.Width - _corner.Width - 12),
                Math.Max(8, size.Height - _corner.Height - 8)));
        drawingContext.Pop();

        drawingContext.Pop();
    }

    private void BuildVisuals(double pixelsPerDip, bool isDark)
    {
        var color = isDark
            ? Color.FromRgb(255, 255, 255)
            : Color.FromRgb(192, 57, 43);

        var brush = new SolidColorBrush(color);
        brush.Freeze();

        var typeface = new Typeface(
            new FontFamily("Microsoft YaHei UI"),
            FontStyles.Normal,
            FontWeights.SemiBold,
            FontStretches.Normal);

        _tile = new FormattedText(
            BuildInfo.WatermarkText,
            CultureInfo.CurrentUICulture,
            FlowDirection.LeftToRight,
            typeface,
            18,
            brush,
            pixelsPerDip);

        _corner = new FormattedText(
            $"{BuildInfo.ProductNameShort} · {BuildInfo.DisplayVersion} · Build {BuildInfo.BuildId}",
            CultureInfo.CurrentUICulture,
            FlowDirection.LeftToRight,
            new Typeface(
                new FontFamily("Microsoft YaHei UI"),
                FontStyles.Normal,
                FontWeights.Normal,
                FontStretches.Normal),
            11,
            brush,
            pixelsPerDip);
    }

    private bool IsDarkBackground()
    {
        var window = Window.GetWindow(this);
        if (window?.Background is not SolidColorBrush brush)
            return false;

        var c = brush.Color;
        var luminance = 0.299 * c.R + 0.587 * c.G + 0.114 * c.B;
        return luminance < 128;
    }
}
