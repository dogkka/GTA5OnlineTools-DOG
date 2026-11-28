#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
	class RepairVehicle : public Command
	{
		using Command::Command;

		virtual void OnCall() override
		{
			auto veh = Self::GetVehicle();
			if (!veh || !veh.IsValid())
			{
				Notifications::Show("修复载具", "请先进入一辆载具。", NotificationType::Warning);
				return;
			}

			if (!veh.HasControl())
			{
				Notifications::Show("修复载具", "暂时没有这辆载具的控制权，稍后再试。", NotificationType::Warning);
				return;
			}

			if (ENTITY::GET_ENTITY_HEALTH(veh.GetHandle()) <= 0)
			{
				Notifications::Show("修复载具", "载具已损毁（残骸无法原地修复）：请用保险理赔 /「修复全部个人载具」或重新生成。", NotificationType::Error);
				return;
			}

			if (veh.Fix())
				Notifications::Show("修复载具", "已修复所有损伤。", NotificationType::Success);
			else
				Notifications::Show("修复载具", "没有检测到损伤（无需修复）。", NotificationType::Info);
		}
	};

	static RepairVehicle _RepairVehicle{"repairvehicle", "修复载具", "修复你当前载具的所有损坏（含发动机/油箱/车身/爆胎/着火）"};
}
