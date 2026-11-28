#include "Menu.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/renderer/Renderer.hpp"
#include "game/frontend/fonts/Fonts.hpp"
#include "submenus/Self.hpp"
#include "submenus/Vehicle.hpp"
#include "submenus/Teleport.hpp"
#include "submenus/Network.hpp"
#include "submenus/Players.hpp"
#include "submenus/Recovery.hpp"
#include "submenus/Settings.hpp"
#include "submenus/Debug.hpp"
#include "submenus/World.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "core/localization/Localization.hpp"
#include "core/memory/ModuleMgr.hpp"
#include "core/logger/LogSink.hpp"
#include "Onboarding.hpp"
#include "Version.hpp"

#include <algorithm>
#include <cstdio>
#include <imgui_internal.h>

namespace YimMenu
{
	void Menu::Init()
	{
		// Arguably the only place this file should be edited at for more menus
		UIManager::AddSubmenu(std::make_shared<Submenus::Self>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Vehicle>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Teleport>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Network>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Players>());
		UIManager::AddSubmenu(std::make_shared<Submenus::World>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Recovery>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Settings>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Debug>());

		Renderer::AddRendererCallback(
		    [&] {
			    ProcessOnboarding();
			    if (!GUI::IsOpen())
				    return;

			    // Rate-limited proof-of-life: shows up in the log while the menu is open so
			    // "menu invisible" reports can be correlated with the D3D12 render diag.
			    {
				    static DWORD s_LastOpenDiag = 0;
				    const DWORD nowTicks = GetTickCount();
				    if (nowTicks - s_LastOpenDiag >= 10000)
				    {
					    s_LastOpenDiag = nowTicks;
					    LOGF(INFO, "Menu open: UI drawn (frame {}, display {:.0f}x{:.0f}).", ImGui::GetFrameCount(), ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);
				    }
			    }

			    ImGui::PushFont(Menu::Font::g_DefaultFont);
			    // [DOG] 固定传承版同款深青底，不再允许自定义
			    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImU32(ImColor(19, 61, 81, 220)));

			    UIManager::Draw();

			    // [DOG] 免费版常驻标识：贴在菜单窗口下沿，截图必带，又不遮 HUD。
			    {
				    ImGuiWindow* menu_window = ImGui::FindWindowByName("##ClassicInputWindow");
				    ImDrawList* dl           = ImGui::GetForegroundDrawList();
				    ImFont* font             = Menu::Font::g_DefaultFont;
				    if (menu_window && dl && font)
				    {
					    char text[128]{};
					    std::snprintf(text, sizeof(text), "DOG 免费版 v%.*s · 完全免费 · 禁止售卖",
					        static_cast<int>(Build::Version.size()), Build::Version.data());
					    const ImVec2 size = font->CalcTextSizeA(13.0f, FLT_MAX, 0.0f, text);
					    const ImVec2 display = ImGui::GetIO().DisplaySize;
					    const float x        = menu_window->Pos.x + 2.0f;
					    const float y        = std::min(menu_window->Pos.y + menu_window->Size.y + 3.0f, display.y - size.y - 2.0f);
					    const ImVec2 pos{x, y};
					    dl->AddText(font, 13.0f, {pos.x + 1.0f, pos.y + 1.0f}, IM_COL32(0, 0, 0, 140), text);
					    dl->AddText(font, 13.0f, pos, IM_COL32(205, 205, 205, 200), text);
				    }
			    }

			    ImGui::PopStyleColor();
			    ImGui::PopFont();
		    },
		    -1);
	}

	static const ImWchar* GetGlyphRangesCyrillicOnly()
	{
		static const ImWchar ranges[] = {
		    0x0400,
		    0x052F,
		    0x2DE0,
		    0x2DFF,
		    0xA640,
		    0xA69F,
		    0,
		};
		return ranges;
	}

	static ImFont* CreateFontWithCjkSupport(ImGuiIO& io, float size)
	{
		ImFontConfig FontCfg{};
		FontCfg.FontDataOwnedByAtlas = false;

		auto font = io.Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t*>(Fonts::MainFont), sizeof(Fonts::MainFont), size, &FontCfg, io.Fonts->GetGlyphRangesDefault());

		FontCfg.MergeMode = true;
		const auto fontsPath = std::filesystem::path(std::getenv("SYSTEMROOT")) / "Fonts";
		for (const auto& candidate : {"msyh.ttc", "msyhbd.ttc", "simhei.ttf", "simsun.ttc", "arialuni.ttf"})
		{
			auto fullPath = fontsPath / candidate;
			if (std::filesystem::exists(fullPath))
			{
				// NOTE: use the simplified-common range (~2500 glyphs). The full CJK range (20k+ glyphs)
				// across all five font sets would overflow the ImGui font atlas and corrupt later fonts
				// (which is why modern themes rendered garbled before).
				io.Fonts->AddFontFromFileTTF(fullPath.string().c_str(), size, &FontCfg, io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
				break;
			}
		}

		const auto arialPath = fontsPath / "arial.ttf";
		if (std::filesystem::exists(arialPath))
			io.Fonts->AddFontFromFileTTF(arialPath.string().c_str(), size, &FontCfg, GetGlyphRangesCyrillicOnly());

		const auto meiryoPath = fontsPath / "meiryo.ttc";
		if (std::filesystem::exists(meiryoPath))
			io.Fonts->AddFontFromFileTTF(meiryoPath.string().c_str(), size, &FontCfg, io.Fonts->GetGlyphRangesJapanese());

		io.Fonts->Build();

		return font;
	}

	void Menu::SetupFonts()
	{
		auto& IO = ImGui::GetIO();
		auto file_path = std::filesystem::path(std::getenv("appdata")) / "YimMenuV2" / "imgui.ini";
		static auto path = file_path.string();
		IO.IniFilename = path.c_str();
		IO.LogFilename = NULL;
		ImFontConfig FontCfg{};
		FontCfg.FontDataOwnedByAtlas = false;

		IO.Fonts->Clear();
		Menu::Font::g_DefaultFont = CreateFontWithCjkSupport(IO, Menu::Font::g_DefaultFontSize);
		Menu::Font::g_OptionsFont = CreateFontWithCjkSupport(IO, Menu::Font::g_OptionsFontSize);
		Menu::Font::g_ChildTitleFont = CreateFontWithCjkSupport(IO, Menu::Font::g_ChildTitleFontSize);
		Menu::Font::g_ChatFont = CreateFontWithCjkSupport(IO, Menu::Font::g_ChatFontSize);
		Menu::Font::g_OverlayFont = CreateFontWithCjkSupport(IO, Menu::Font::g_OverlayFontSize);
		static const ImWchar full_range[] = {0x0020, 0xFFFF, 0};
		Menu::Font::g_AwesomeFont = IO.Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t*>(Fonts::IconFont), sizeof(Fonts::IconFont), Menu::Font::g_AwesomeFontSize, &FontCfg, full_range);
		Menu::Font::g_HudBigFont = IO.Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t*>(Fonts::MainFont), sizeof(Fonts::MainFont), Menu::Font::g_HudBigFontSize, &FontCfg, IO.Fonts->GetGlyphRangesDefault());
		IO.FontGlobalScale = Menu::Font::g_DefaultFontScale;

		UIManager::SetOptionsFont(Menu::Font::g_OptionsFont);
		Renderer::SetFontsUpdated();
	}
}
