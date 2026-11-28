#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/data/Weapons.hpp"
#include "game/gta/Stats.hpp"
#include "game/pointers/Pointers.hpp"

namespace YimMenu::Features
{
	class GiveAllWeapons : public Command
	{
		using Command::Command;

		virtual void OnCall() override
		{
			for (auto weapon : g_WeaponHashes)
				Self::GetPed().GiveWeapon(weapon);

			// [DOG 2026-10-13] 刷枪持久化：立即提交一次统计保存，减少「换战局 / 重上号武器消失」的情况
			//（未确认保存成功时，可再点「账号进度 → 保存在线进度」或打开一次「枪柜」保存配置）
			if (Pointers.IsSessionStarted && *Pointers.IsSessionStarted)
			{
				if (Stats::SaveStats())
					Notifications::Show("获得全部武器", "已获得全部武器，并已提交存档保存。", NotificationType::Success);
				else
					Notifications::Show("获得全部武器", "已获得全部武器；保存未立即确认——可再点「保存在线进度」或打开一次「枪柜」以保存配置。", NotificationType::Warning);
			}
			else
			{
				Notifications::Show("获得全部武器", "已获得全部武器（当前不在在线战局，未涉及存档保存）。", NotificationType::Info);
			}
		}
	};

	static GiveAllWeapons _GiveAllWeapons{"giveallweapons", "获得全部武器", "将全部武器添加到角色物品栏。"};
}
