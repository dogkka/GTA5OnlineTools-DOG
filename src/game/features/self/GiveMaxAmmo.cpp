#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/data/Weapons.hpp"
#include "game/gta/Stats.hpp"
#include "game/pointers/Pointers.hpp"

namespace YimMenu::Features
{
	class GiveMaxAmmo : public Command
	{
		using Command::Command;

		virtual void OnCall() override
		{
			for (auto weapon : g_WeaponHashes)
			{
				Self::GetPed().SetMaxAmmoForWeapon(weapon);
			}

			// [DOG 2026-10-13] 与「获得全部武器」一致的持久化处理
			if (Pointers.IsSessionStarted && *Pointers.IsSessionStarted)
			{
				if (Stats::SaveStats())
					Notifications::Show("补满弹药", "弹药已补满，并已提交存档保存。", NotificationType::Success);
				else
					Notifications::Show("补满弹药", "弹药已补满；保存未立即确认（可点「保存在线进度」补一次）。", NotificationType::Warning);
			}
			else
			{
				Notifications::Show("补满弹药", "弹药已补满（当前不在在线战局）。", NotificationType::Info);
			}
		}
	};

	static GiveMaxAmmo _GiveMaxAmmo{"givemaxammo", "补满弹药", "将你的弹药补充到上限。"};
}
