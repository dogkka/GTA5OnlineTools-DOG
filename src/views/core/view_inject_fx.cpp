#include "pointers.hpp"
#include "views/view.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace big
{
	// [DOG] 传承版注入动效（与增强版 2.1.44 同一套节奏/文案）
	// 0-8 秒：居中「DOG」+ 小助手名 + 免费声明；8-30 秒：右上角常驻免费声明卡片。
	// 纯前景绘制，无窗口、无交互、不写 imgui.ini。
	namespace dog_fx
	{
		constexpr float k_duration          = 30.0f;
		constexpr float k_full_end          = 8.0f;
		constexpr float k_corner_start      = 8.2f;
		constexpr float k_corner_fade_begin = 29.0f;
		constexpr float k_corner_end        = 30.0f;

		constexpr float k_band_open_end  = 0.9f;
		constexpr float k_title_in_start = 0.6f;
		constexpr float k_title_in_end   = 1.8f;
		constexpr float k_name_in_start  = 1.2f;
		constexpr float k_name_in_end    = 2.2f;
		constexpr float k_hold_end       = 6.6f;
		constexpr float k_fade_end       = 8.0f;

		constexpr ImVec4 k_title_color{1.00f, 0.84f, 0.36f, 1.0f};
		constexpr ImVec4 k_name_color{0.36f, 0.95f, 0.76f, 1.0f};
		constexpr ImVec4 k_free_color{1.00f, 1.00f, 1.00f, 1.0f};
		constexpr ImVec4 k_band_color{0.30f, 0.90f, 0.76f, 1.0f};

		constexpr float k_title_size = 54.0f;
		constexpr float k_name_size  = 21.0f;
		constexpr float k_free_size  = 16.0f;
		constexpr float k_band_width = 560.0f;
		constexpr float k_band_thickness = 3.0f;
		constexpr float k_band_glow_height = 40.0f;
		constexpr float k_screen_anchor_y = 0.42f;
		constexpr float k_rise_distance = 18.0f;

		float clamp01(float value)
		{
			return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
		}

		float ease_out_cubic(float t)
		{
			t = clamp01(t);
			const float f = 1.0f - t;
			return 1.0f - f * f * f;
		}

		float ease_in_out_cubic(float t)
		{
			t = clamp01(t);
			return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
		}

		float ease_out_back(float t)
		{
			t = clamp01(t);
			constexpr float c1 = 1.70158f;
			constexpr float c3 = c1 + 1.0f;
			const float f     = t - 1.0f;
			return 1.0f + c3 * f * f * f + c1 * f * f;
		}

		ImU32 with_alpha(const ImVec4& color, float alpha)
		{
			return ImGui::ColorConvertFloat4ToU32({color.x, color.y, color.z, color.w * alpha});
		}

		void draw_text(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, const ImVec4& color, const char* text, float alpha, float glow)
		{
			if (!font || !text || alpha <= 0.001f)
				return;

			if (glow > 0.0f)
			{
				const ImU32 halo = with_alpha(color, alpha * 0.16f * glow);
				dl->AddText(font, size, {pos.x - 1.5f, pos.y}, halo, text);
				dl->AddText(font, size, {pos.x + 1.5f, pos.y}, halo, text);
				dl->AddText(font, size, {pos.x, pos.y - 1.5f}, halo, text);
				dl->AddText(font, size, {pos.x, pos.y + 1.5f}, halo, text);
			}

			dl->AddText(font, size, pos, with_alpha(color, alpha), text);
		}

		void draw_centered(ImDrawList* dl, ImFont* font, float size, float cx, float cy, const ImVec4& color, const char* text, float alpha, float glow, ImVec2& out_min, ImVec2& out_max)
		{
			if (!font || !text)
				return;

			const ImVec2 text_size = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
			out_min                = {cx - text_size.x * 0.5f, cy - text_size.y * 0.5f};
			out_max                = {cx + text_size.x * 0.5f, cy + text_size.y * 0.5f};
			draw_text(dl, font, size, out_min, color, text, alpha, glow);
		}

		void draw_corner_card(ImDrawList* dl, float t, float screen_w)
		{
			if (t < k_corner_start)
				return;

			float alpha = clamp01((t - k_corner_start) / 0.8f);
			if (t > k_corner_fade_begin)
				alpha *= clamp01(1.0f - (t - k_corner_fade_begin) / (k_corner_end - k_corner_fade_begin));
			if (alpha <= 0.001f)
				return;

			ImFont* font = g.window.font_sub_title;
			if (!font)
				return;

			constexpr float w = 316.0f;
			constexpr float h = 82.0f;
			const float x     = screen_w - w - 24.0f;
			const float y     = 92.0f;

			dl->AddRectFilled({x, y}, {x + w, y + h}, IM_COL32(8, 9, 12, static_cast<int>(190 * alpha)), 8.0f);
			dl->AddRect({x, y}, {x + w, y + h}, with_alpha(k_title_color, 0.55f * alpha), 8.0f, 0, 1.5f);

			draw_text(dl, font, 19.0f, {x + 14.0f, y + 10.0f}, k_title_color, "DOG 免费版", alpha, 0.25f);
			draw_text(dl, font, 14.0f, {x + 14.0f, y + 38.0f}, k_free_color, "完全免费 · 禁止售卖", alpha, 0.0f);
			draw_text(dl, font, 12.5f, {x + 14.0f, y + 60.0f}, k_name_color, "GTA5 线上小助手", alpha, 0.0f);
		}

		void draw()
		{
			static const auto start = std::chrono::steady_clock::now();
			static bool finished    = false;
			if (finished)
				return;

			const float t = std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count();
			if (t >= k_duration)
			{
				finished = true;
				return;
			}

			if (!g_pointers || !g_pointers->m_gta.m_resolution_x || !g_pointers->m_gta.m_resolution_y)
				return;

			ImDrawList* dl = ImGui::GetForegroundDrawList();
			if (!dl)
				return;

			const float screen_w = static_cast<float>(*g_pointers->m_gta.m_resolution_x);
			const float screen_h = static_cast<float>(*g_pointers->m_gta.m_resolution_y);

			if (t >= k_full_end)
			{
				draw_corner_card(dl, t, screen_w);
				return;
			}

			ImFont* title_font = g.window.font_title ? g.window.font_title : ImGui::GetFont();
			ImFont* text_font  = g.window.font_sub_title ? g.window.font_sub_title : ImGui::GetFont();
			if (!title_font || !text_font)
				return;

			const float cx = screen_w * 0.5f;
			const float cy = screen_h * k_screen_anchor_y;

			float alpha = 1.0f;
			float rise  = 0.0f;
			if (t > k_hold_end)
			{
				const float p = ease_in_out_cubic((t - k_hold_end) / (k_fade_end - k_hold_end));
				alpha         = 1.0f - p;
				rise          = p * k_rise_distance;
			}

			float breath = 1.0f;
			if (t > 2.8f && t < k_hold_end)
				breath = 1.0f + 0.15f * std::sin((t - 2.8f) * 2.0f * 3.14159265f / 1.2f);

			const float origin_y = cy - rise;
			const float band_y   = origin_y - 92.0f;
			const float title_y  = origin_y - 48.0f;
			const float name_y   = origin_y + 28.0f;
			const float free_y   = origin_y + 56.0f;

			// ① 光带
			{
				float band_p = ease_out_cubic(t / k_band_open_end);
				if (t > k_hold_end)
					band_p *= 1.0f - ease_in_out_cubic((t - k_hold_end) / (k_fade_end - k_hold_end));

				const float half_w = k_band_width * 0.5f * band_p;
				if (half_w > 1.0f)
				{
					const ImU32 edge = with_alpha(k_band_color, 0.0f);
					const ImU32 core = with_alpha(k_band_color, alpha * 0.95f);

					dl->AddRectFilledMultiColor({cx - half_w, band_y}, {cx, band_y + k_band_thickness}, edge, core, core, edge);
					dl->AddRectFilledMultiColor({cx, band_y}, {cx + half_w, band_y + k_band_thickness}, core, edge, edge, core);

					const ImU32 halo = with_alpha(k_band_color, alpha * 0.16f);
					dl->AddRectFilledMultiColor({cx - half_w, band_y + k_band_thickness},
					    {cx + half_w, band_y + k_band_thickness + k_band_glow_height},
					    halo, halo, edge, edge);
				}
			}

			// ② 主字「DOG」
			ImVec2 title_min{}, title_max{};
			if (t >= k_title_in_start)
			{
				const float p     = ease_out_back((t - k_title_in_start) / (k_title_in_end - k_title_in_start));
				const float fade  = clamp01((t - k_title_in_start) / 0.35f);
				const float scale = 0.8f + 0.2f * p;
				const float size  = k_title_size * scale;
				const ImVec2 ts   = title_font->CalcTextSizeA(size, FLT_MAX, 0.0f, "DOG");

				title_min = {cx - ts.x * 0.5f, title_y - ts.y * 0.5f};
				title_max = {cx + ts.x * 0.5f, title_y + ts.y * 0.5f};

				draw_text(dl, title_font, size, title_min, k_title_color, "DOG", fade * alpha, breath);
			}

			// ③ 小助手名 + 免费声明
			ImVec2 name_min{}, name_max{}, free_min{}, free_max{};
			if (t >= k_name_in_start)
			{
				const float p = ease_out_cubic((t - k_name_in_start) / (k_name_in_end - k_name_in_start));
				draw_centered(dl, text_font, k_name_size, cx, name_y, k_name_color, "GTA5 线上小助手 · DOG 免费版", p * alpha, 0.2f, name_min, name_max);
				draw_centered(dl, text_font, k_free_size, cx, free_y, k_free_color, "DOG 二开版 · 完全免费", p * alpha, 0.0f, free_min, free_max);
			}
		}
	}

	void view::inject_fx()
	{
		dog_fx::draw();
	}
}
