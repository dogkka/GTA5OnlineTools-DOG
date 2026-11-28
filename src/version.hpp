#pragma once

namespace big
{
	struct version
	{
		static const char* GIT_SHA1;
		static const char* GIT_DATE;
		static const char* GIT_COMMIT_SUBJECT;
		static const char* GIT_BRANCH;

		// [DOG] 免费线对外版本号（与外壳 2.1.44 对齐；发版时只改这里）
		static constexpr const char* FREE_DISPLAY = "2.1.44-free";
	};
}
