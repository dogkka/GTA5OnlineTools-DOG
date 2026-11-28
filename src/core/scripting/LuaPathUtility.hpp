#pragma once
// [DOG] 脚本路径工具：容忍"路径重定向/虚拟化"（2.1.42）
//
// 背景：部分环境下 %AppData% 或脚本目录会被重定向/虚拟化（按包重定向、跨卷
// junction、目录挂载等）。此时"同一目录"的 fs::canonical 结果可能带不同的根名
// （例如目录给 C:\...、文件给 D:\...），直接 lexically_relative 会得到空路径——
// 旧实现于是把 scripts 目录内的脚本全部静默丢弃：表现为"设置 → Lua 脚本"页面
// 空白、require 模块加载失败。
//
// 本工具在根名一致时保持 lexically_relative 的零开销快路径；仅在计算失败时
// 才退化为"目录等价性"判定（equivalent 比较文件标识，跨命名空间的同一目录
// 仍判等），因此不会改变正常环境下的行为，也不会放宽"目录外"的拒绝语义。
#include <filesystem>
#include <optional>

#include <windows.h>

namespace YimMenu::LuaPath
{
	// 两个路径是否指向同一物理目录/文件（跨重定向命名空间同样成立）
	inline bool IsSameEntity(const std::filesystem::path& lhs, const std::filesystem::path& rhs)
	{
		std::error_code ec;
		const auto same = std::filesystem::equivalent(lhs, rhs, ec);
		return !ec && same;
	}

	// path 相对 root 的路径；path 不在 root 内时返回 nullopt，path == root 时返回空路径
	inline std::optional<std::filesystem::path> RelativeTo(const std::filesystem::path& path, const std::filesystem::path& root)
	{
		namespace fs = std::filesystem;

		auto relative = path.lexically_relative(root);
		if (!relative.empty() && !relative.has_root_path() && *relative.begin() != "..")
			return relative;

		// 直接计算失败（根名不一致 / 大小写差异 / 真实越界）→ 用等价性做权威判定：
		// 只有能证明祖先目录与 root 是同一物理目录，才认为 path 位于 root 内。
		if (IsSameEntity(path, root))
			return fs::path{};

		auto tail = path.filename();
		auto current = path.parent_path();
		for (int depth = 0; depth < 64 && !current.empty(); ++depth)
		{
			if (IsSameEntity(current, root))
				return tail;

			const auto parent = current.parent_path();
			if (parent == current)
				break;
			tail = current.filename() / tail;
			current = parent;
		}
		return std::nullopt;
	}

	// path 是否位于 root 内（不含 root 自身）
	inline bool IsDescendant(const std::filesystem::path& path, const std::filesystem::path& root)
	{
		const auto relative = RelativeTo(path, root);
		if (!relative || relative->empty())
			return false;
		return *relative->begin() != "." && !relative->has_root_path() && *relative->begin() != "..";
	}

	// 是否为"链接目录"（符号链接 / junction / 挂载点）——基于重解析点属性；
	// 不依赖 canonical（重定向环境下 canonical 对比会误报）
	inline bool IsLinkedDirectory(const std::filesystem::path& path)
	{
		const auto attributes = ::GetFileAttributesW(path.c_str());
		return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
	}
}
