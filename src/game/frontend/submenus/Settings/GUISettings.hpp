#pragma once

#include "core/frontend/manager/Category.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu
{
	// [DOG] 免费版固定单一风格：颜色/圆角/布局自定义已停用
	std::shared_ptr<Category> DrawGUISettingsMenu();
	void InitializeColorCommands();
	void SyncColorCommandsToStyle();
	void ApplyThemeToImGui();
}
