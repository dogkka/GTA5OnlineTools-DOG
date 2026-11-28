#include "gui.hpp"
#include "version.hpp"
#include "views/view.hpp"

#include <algorithm>
#include <cstdio>
#include <imgui_internal.h>

namespace big
{
	// [DOG] 免费版常驻标识：菜单打开时固定在左下角，截图也能带出去。
	void view::free_badge()
	{
		if (!g_gui || !g_gui->is_open())
			return;

		ImGuiWindow* menu_window = ImGui::FindWindowByName("main");
		ImDrawList* dl = ImGui::GetForegroundDrawList();
		ImFont* font   = g.window.font_small ? g.window.font_small : ImGui::GetFont();
		if (!menu_window || !dl || !font)
			return;

		char text[128]{};
		std::snprintf(text, sizeof(text), "DOG 免费版 %s · 完全免费 · 禁止售卖", version::FREE_DISPLAY);

		const ImVec2 size = font->CalcTextSizeA(13.0f, FLT_MAX, 0.0f, text);
		const ImVec2 display = ImGui::GetIO().DisplaySize;
		const ImVec2 pos{menu_window->Pos.x + 2.0f,
		    std::min(menu_window->Pos.y + menu_window->Size.y + 3.0f, display.y - size.y - 2.0f)};
		dl->AddText(font, 13.0f, {pos.x + 1.0f, pos.y + 1.0f}, IM_COL32(0, 0, 0, 140), text);
		dl->AddText(font, 13.0f, pos, IM_COL32(205, 205, 205, 200), text);
	}
}
