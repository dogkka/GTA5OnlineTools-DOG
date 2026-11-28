#include "Submenu.hpp"
#include "core/localization/Localization.hpp"
#include "core/logger/Breadcrumbs.hpp"

#include <cstdio>

namespace YimMenu
{
	void Submenu::SetActiveCategory(const std::shared_ptr<Category> category)
	{
		m_ActiveCategory = category;
		if (category)
		{
			char detail[Breadcrumbs::kDetailSize];
			std::snprintf(detail, sizeof(detail), "category: %s", category->m_Name.c_str());
			Breadcrumbs::Record("ui", detail);
		}
	}

	void Submenu::AddCategory(std::shared_ptr<Category>&& category)
	{
		if (!m_ActiveCategory)
			m_ActiveCategory = category;

		m_Categories.push_back(std::move(category));
	}

	void Submenu::RemoveCategory(const std::shared_ptr<Category>& category)
	{
		std::erase(m_Categories, category);
		if (m_ActiveCategory == category)
			m_ActiveCategory = m_Categories.empty() ? nullptr : m_Categories.front();
	}

	void Submenu::DrawCategorySelectors()
	{
		for (auto& category : m_Categories)
		{
			if (category)
			{
				auto& style = ImGui::GetStyle();
				auto color = style.Colors[ImGuiCol_Button];
				color.w -= 0.5;

				auto active = category == GetActiveCategory();

				if (!active)
					ImGui::PushStyleColor(ImGuiCol_Button, color);

				const auto translatedName = Localization::Translate(category->m_Name);
				if (ImGui::Button(translatedName.c_str(), ImVec2(category->GetLength(), 35)))
				{
					SetActiveCategory(category);
				}

				if (!active)
					ImGui::PopStyleColor();

				if (m_Categories.back() != category)
					ImGui::SameLine();
			}
		}
	}

	void Submenu::Draw()
	{
		if (m_ActiveCategory)
		{
			m_ActiveCategory->Draw();
		}
	}
}
