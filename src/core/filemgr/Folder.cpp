#include "Folder.hpp"
#include "FileMgr.hpp"

namespace YimMenu
{
	Folder::Folder(const std::filesystem::path& path) :
	    BaseObj(path)
	{
	}

	File Folder::GetFile(std::filesystem::path file_path) const
	{
		if (file_path.is_absolute())
			throw std::invalid_argument("folder#get_file requires a relative path.");

		// [DOG 2026-10-13] 禁止对路径做宽→本地代码页转换：不可映射字符（emoji/特殊符号）会抛
		// ERROR_NO_UNICODE_TRANSLATION(1113)「No mapping for the Unicode character exists...」。
		// 改为按宽字符路径组件检查 ".."（无任何码页转换）。
		for (const auto& component : file_path)
		{
			if (component.native() == L"..")
				throw std::invalid_argument("Relative path traversal is not allowed, refrain from using \"..\" in file paths.");
		}

		return File(m_Path / file_path);
	}
}
