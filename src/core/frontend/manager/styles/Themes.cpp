#include "Themes.hpp"

namespace YimMenu
{
	void DefaultStyle()
	{
		ImGuiStyle& style = ImGui::GetStyle();
		// [DOG] 免费版固定「DOG 经典」配色：对齐传承版（深青底 + 蓝按钮）。
		// 不再提供颜色/圆角/布局自定义，保证所有用户看到同一套视觉。

		// Text
		style.Colors[ImGuiCol_Text]                  = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		// 传承版原值是 0.24 深灰，在深青底上几乎看不清；这里提亮成淡蓝灰
		style.Colors[ImGuiCol_TextDisabled]          = ImVec4(0.60f, 0.68f, 0.74f, 0.85f);
		style.Colors[ImGuiCol_TextSelectedBg]        = ImVec4(0.25f, 1.00f, 0.00f, 0.43f);

		// Backgrounds（深青，与传承版同色，220 alpha）
		style.Colors[ImGuiCol_WindowBg]              = ImVec4(0.075f, 0.239f, 0.318f, 0.863f);
		style.Colors[ImGuiCol_ChildBg]               = ImVec4(0.075f, 0.239f, 0.318f, 0.863f);
		style.Colors[ImGuiCol_PopupBg]               = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);

		// Borders
		// 传承版用 0.80 白边 + WindowBorderSize=0；这里改成柔和蓝灰边，避免刺眼
		style.Colors[ImGuiCol_Border]                = ImVec4(0.55f, 0.62f, 0.70f, 0.45f);
		style.Colors[ImGuiCol_BorderShadow]          = ImVec4(0.92f, 0.91f, 0.88f, 0.00f);

		// Frames（传承版 frame 色 + hover/active 递进）
		style.Colors[ImGuiCol_FrameBg]               = ImVec4(0.267f, 0.267f, 0.388f, 0.686f);
		style.Colors[ImGuiCol_FrameBgHovered]        = ImVec4(0.407f, 0.407f, 0.528f, 0.686f);
		style.Colors[ImGuiCol_FrameBgActive]         = ImVec4(0.567f, 0.567f, 0.688f, 0.686f);

		// Title bars
		style.Colors[ImGuiCol_TitleBg]               = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
		style.Colors[ImGuiCol_TitleBgActive]         = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
		style.Colors[ImGuiCol_TitleBgCollapsed]      = ImVec4(1.00f, 0.98f, 0.95f, 0.75f);

		// Menus/tabs
		style.Colors[ImGuiCol_MenuBarBg]             = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
		style.Colors[ImGuiCol_Tab]                   = ImVec4(0.114f, 0.404f, 0.710f, 0.60f);
		style.Colors[ImGuiCol_TabHovered]            = ImVec4(0.264f, 0.554f, 0.860f, 0.80f);
		style.Colors[ImGuiCol_TabActive]             = ImVec4(0.114f, 0.404f, 0.710f, 1.00f);
		style.Colors[ImGuiCol_TabUnfocused]          = ImVec4(0.10f, 0.30f, 0.45f, 0.60f);
		style.Colors[ImGuiCol_TabUnfocusedActive]    = ImVec4(0.114f, 0.404f, 0.710f, 0.80f);
		style.Colors[ImGuiCol_TabSelectedOverline]   = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
		style.Colors[ImGuiCol_TabDimmed]             = ImVec4(0.10f, 0.30f, 0.45f, 0.45f);
		style.Colors[ImGuiCol_TabDimmedSelected]     = ImVec4(0.114f, 0.404f, 0.710f, 0.55f);
		style.Colors[ImGuiCol_TabDimmedSelectedOverline] = ImVec4(0.26f, 0.59f, 0.98f, 0.60f);

		// Tables（统计页 / Lua 脚本可能用到）
		style.Colors[ImGuiCol_TableHeaderBg]         = ImVec4(0.10f, 0.30f, 0.45f, 1.00f);
		style.Colors[ImGuiCol_TableBorderStrong]     = ImVec4(0.45f, 0.55f, 0.65f, 0.55f);
		style.Colors[ImGuiCol_TableBorderLight]      = ImVec4(0.45f, 0.55f, 0.65f, 0.25f);
		style.Colors[ImGuiCol_TableRowBg]            = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		style.Colors[ImGuiCol_TableRowBgAlt]         = ImVec4(1.00f, 1.00f, 1.00f, 0.04f);

		// Text link / caret / tree lines
		style.Colors[ImGuiCol_TextLink]              = ImVec4(0.35f, 0.70f, 1.00f, 1.00f);
		style.Colors[ImGuiCol_InputTextCursor]       = ImVec4(0.85f, 0.92f, 1.00f, 1.00f);
		style.Colors[ImGuiCol_TreeLines]             = ImVec4(0.45f, 0.55f, 0.65f, 0.40f);

		// Scrollbar
		style.Colors[ImGuiCol_ScrollbarBg]           = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
		style.Colors[ImGuiCol_ScrollbarGrab]         = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
		style.Colors[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
		style.Colors[ImGuiCol_ScrollbarGrabActive]   = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);

		// Checkmarks, sliders
		style.Colors[ImGuiCol_CheckMark]             = ImVec4(1.00f, 0.98f, 0.95f, 0.61f);
		style.Colors[ImGuiCol_SliderGrab]            = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
		style.Colors[ImGuiCol_SliderGrabActive]      = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);

		// Buttons（传承版 button 色 + hover/active 递进）
		style.Colors[ImGuiCol_Button]                = ImVec4(0.114f, 0.404f, 0.710f, 0.686f);
		style.Colors[ImGuiCol_ButtonHovered]         = ImVec4(0.264f, 0.554f, 0.860f, 0.686f);
		style.Colors[ImGuiCol_ButtonActive]          = ImVec4(0.444f, 0.734f, 1.00f, 0.686f);

		// Headers
		style.Colors[ImGuiCol_Header]                = ImVec4(0.30f, 0.29f, 0.32f, 1.00f);
		style.Colors[ImGuiCol_HeaderHovered]         = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
		style.Colors[ImGuiCol_HeaderActive]          = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);

		// Separators
		style.Colors[ImGuiCol_Separator]             = ImVec4(0.45f, 0.55f, 0.65f, 0.40f);
		style.Colors[ImGuiCol_SeparatorHovered]      = ImVec4(0.26f, 0.59f, 0.98f, 0.78f);
		style.Colors[ImGuiCol_SeparatorActive]       = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);

		// Resize grips
		style.Colors[ImGuiCol_ResizeGrip]            = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		style.Colors[ImGuiCol_ResizeGripHovered]     = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
		style.Colors[ImGuiCol_ResizeGripActive]      = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);

		// Plots
		style.Colors[ImGuiCol_PlotLines]             = ImVec4(0.40f, 0.39f, 0.38f, 0.63f);
		style.Colors[ImGuiCol_PlotLinesHovered]      = ImVec4(0.25f, 1.00f, 0.00f, 1.00f);
		style.Colors[ImGuiCol_PlotHistogram]         = ImVec4(0.40f, 0.39f, 0.38f, 0.63f);
		style.Colors[ImGuiCol_PlotHistogramHovered]  = ImVec4(0.25f, 1.00f, 0.00f, 1.00f);

		// Drag & drop / navigation
		style.Colors[ImGuiCol_DragDropTarget]        = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
		style.Colors[ImGuiCol_NavHighlight]          = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
		style.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
		style.Colors[ImGuiCol_NavWindowingDimBg]     = ImVec4(0.20f, 0.20f, 0.20f, 0.20f);

		// Modal/background dimming
		style.Colors[ImGuiCol_ModalWindowDimBg]      = ImVec4(0.10f, 0.10f, 0.10f, 0.35f);

		// Rounding（沿用传承版：窗口 10 / 控件 4 / 滚动条 9 / 抓取 3）
		style.WindowBorderSize  = 0.0f;
		style.WindowRounding    = 10.0f;
		style.FrameRounding     = 4.0f;
		style.ChildRounding     = 4.0f;
		style.PopupRounding     = 4.0f;
		style.ScrollbarRounding = 9.0f;
		style.GrabRounding      = 3.0f;
		style.TabRounding       = 4.0f;
	}

	void SetupStyle()
	{
		// [DOG] 免费版固定单一风格：只应用内置「DOG 经典」配色，
		// 不再加载 themes.json、不再注册颜色/圆角自定义命令。
		DefaultStyle();
	}
}
