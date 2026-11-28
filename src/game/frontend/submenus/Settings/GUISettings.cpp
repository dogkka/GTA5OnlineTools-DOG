#include "GUISettings.hpp"
#include "core/frontend/manager/styles/Themes.hpp"

namespace YimMenu
{
	// [DOG] 免费版固定单一风格：不再注册颜色/圆角命令，也不读写 themes.json。
	// 颜色、圆角统一由 Themes.cpp 的 DefaultStyle()（DOG 经典）决定。
	void InitializeColorCommands()
	{
	}

	void SyncColorCommandsToStyle()
	{
	}

	void ApplyThemeToImGui()
	{
		DefaultStyle();
	}

	std::shared_ptr<Category> DrawGUISettingsMenu()
	{
		auto category = std::make_shared<Category>("界面自定义");
		auto group    = std::make_shared<Group>("界面自定义");
		group->AddItem(std::make_shared<ImGuiItem>([] {
			ImGui::TextDisabled("免费版已固定为 DOG 经典配色，不提供颜色/圆角/布局调整。");
		}));
		category->AddItem(group);
		return category;
	}
}
