param(
    [string]$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
)

$ErrorActionPreference = 'Stop'

$sha = (git -C $RepoRoot rev-parse --short HEAD).Trim()
if ([string]::IsNullOrWhiteSpace($sha)) {
    throw '无法读取 git short SHA'
}

$dirty = (git -C $RepoRoot status --porcelain |
    Where-Object { $_ -notmatch 'BuildInfo\.Git\.cs' }).Count -gt 0
if ($dirty) {
    $sha = "$sha-dirty"
}

$target = Join-Path $RepoRoot 'GTA5OnlineTools\Utils\BuildInfo.Git.cs'
$content = @"
namespace GTA5OnlineTools.Utils;

/// <summary>
/// 由 tools/update-buildinfo.ps1 在构建前更新；源码仓库保留一个可编译的默认值。
/// </summary>
public static partial class BuildInfo
{
    public const string GitShortSha = "$sha";
}
"@

[IO.File]::WriteAllText($target, $content, (New-Object System.Text.UTF8Encoding($false)))
Write-Host "BuildInfo.Git.cs -> $sha"
