#pragma once
#include <iostream>
#include <string>

namespace YimMenu
{
	// Function to trim leading and trailing whitespace from a string
	inline std::string TrimString(std::string& str)
	{
		auto start = str.begin();
		auto end = str.end();

		// Find the first non-whitespace character from the start
		while (start != end && std::isspace(*start))
		{
			++start;
		}

		// Find the last non-whitespace character from the end
		while (start != end && std::isspace(*(end - 1)))
		{
			--end;
		}

		return std::string(start, end);
	}

	inline std::string TrimString(char* str)
	{
		std::string value = str;
		return TrimString(value);
	}

	inline void StrCpySafe(char* dest, const char* src, int dest_size)
	{
		auto len = dest_size - 1;
		strncpy(dest, src, len);
		if (strlen(src) > len)
			dest[len] = '\0';
	}

	inline void ReplaceString(std::string& str, const char* str1, const char* str2)
	{
		size_t pos = 0;
		while ((pos = str.find(str1, pos)) != std::string::npos)
			str.replace(pos, strlen(str1), str2);
	}

	// [DOG] 清理 Windows 路径组件中的非法字符（保留中文等 Unicode，仅按字节剔除非法 ASCII；
	// 用于用户输入的文件名/文件夹名 —— 非法字符会令 std::filesystem 直接抛异常）
	inline std::string SanitizePathComponent(std::string str)
	{
		std::string result;
		result.reserve(str.size());
		for (unsigned char ch : str)
		{
			if (ch < 0x20 || ch == '<' || ch == '>' || ch == ':' || ch == '"' || ch == '/' || ch == '\\' || ch == '|' || ch == '?' || ch == '*')
				continue;
			result.push_back(static_cast<char>(ch));
		}
		while (!result.empty() && (result.back() == '.' || result.back() == ' '))
			result.pop_back();
		return result;
	}
}
