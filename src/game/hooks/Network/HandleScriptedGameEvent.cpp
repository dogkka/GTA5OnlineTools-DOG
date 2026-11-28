#include "game/backend/Self.hpp"
#include "game/hooks/Hooks.hpp"
#include "game/pointers/Pointers.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/features/protections/ScriptEventProtection.hpp"
#include "types/network/netGameEvent.hpp"
#include "types/script/globals/GPBD_FM_3.hpp"
#include "types/script/globals/GlobalPlayerBD.hpp"
#include "types/script/ScriptEvent.hpp"
#include "core/scripting/LuaManager.hpp"
#include "core/scripting/LuaUtils.hpp"
#include "core/util/Joaat.hpp"

#include <chrono>
#include <atomic>
#include <string_view>
#include <unordered_set>
#include <unordered_map>

namespace YimMenu::Hooks
{
	// [DOG] 畸形脚本事件可能被高频重放，日志 5 秒最多一条，避免刷盘。
	static bool ShouldLogMalformedScriptEvent()
	{
		static std::atomic<DWORD> last_tick{0};
		const DWORD now = GetTickCount();
		DWORD previous = last_tick.load(std::memory_order_relaxed);
		if (previous != 0 && now - previous < 5000)
			return false;
		return last_tick.compare_exchange_strong(previous, now, std::memory_order_relaxed);
	}

	// [DOG] 防护策略：按事件类型校验最小载荷。m_ArgsSize 单位是字节
	// （见 CScriptedGameEvent::Deserialize 的 ReadArrayBytes），
	// 结构体 GetSize() 也返回字节，两者可以直接比较。
	static const char* ValidateScriptEventArgs(std::uint32_t index, std::uint32_t args_size)
	{
		if (args_size < sizeof(SCRIPT_EVENT) || args_size > sizeof(std::int64_t) * 54)
			return "malformed-size";

		switch (static_cast<ScriptEventIndex>(index))
		{
		case ScriptEventIndex::Bounty:
			if (args_size < SCRIPT_EVENT_BOUNTY::GetSize())
				return "malformed-size";
			break;
		case ScriptEventIndex::SendTextLabelSMS:
			if (args_size < SCRIPT_EVENT_SEND_TEXT_LABEL_MESSAGE::GetSize())
				return "malformed-size";
			break;
		case ScriptEventIndex::InteriorControl:
			if (args_size < sizeof(SCRIPT_EVENT_SEND_TO_INTERIOR))
				return "malformed-size";
			break;
		case ScriptEventIndex::Teleport:
			if (args_size < sizeof(SCRIPT_EVENT_SEND_TO_PROPERTY))
				return "malformed-size";
			break;
		case ScriptEventIndex::StartScriptBegin:
			if (args_size < sizeof(SCRIPT_EVENT_FORCE_PLAYER_ON_MISSION))
				return "malformed-size";
			break;
		case ScriptEventIndex::StartScriptProceed:
			if (args_size < sizeof(SCRIPT_EVENT_FORCE_PLAYER_ON_MISSION_SERVER_ACK))
				return "malformed-size";
			break;
		default:
			break;
		}

		return nullptr;
	}

	// [DOG] 防护策略：公开链路里最常见的越界参数（TSE / 强制活动 / 传送）。
	// 这些检查不依赖防护分类开关，属于崩溃安全底线。
	static const char* ValidateScriptEventParams(std::uint32_t index, const std::int64_t* args, std::uint32_t args_size)
	{
		if (!args || args_size < 3 * 8)
			return "malformed-size";

		const auto a3 = args_size >= 4 * 8 ? args[3] : 0;

		switch (static_cast<ScriptEventIndex>(index))
		{
		case ScriptEventIndex::TSECommand:
			if (args_size < 4 * 8)
				return "malformed-size";
			if (a3 != static_cast<std::int64_t>(ScriptEventIndex::TSECommandRotateCam)
			    && a3 != static_cast<std::int64_t>(ScriptEventIndex::TSECommandSound)
			    && a3 != static_cast<std::int64_t>(ScriptEventIndex::TSECommandLaunchHeist)
			    && a3 != 0)
				return "invalid-params";
			break;
		case ScriptEventIndex::TSECommandRotateCam:
		case ScriptEventIndex::TSECommandLaunchHeist:
			if (args_size < 4 * 8)
				return "malformed-size";
			if (a3 < 0 || a3 > 1000)
				return "invalid-params";
			break;
		case ScriptEventIndex::TSECommandSound:
			if (args_size < 4 * 8)
				return "malformed-size";
			if (a3 < 0 || a3 > 10000)
				return "invalid-params";
			break;
		case ScriptEventIndex::StartActivity:
			if (args_size < 4 * 8)
				return "malformed-size";
			if (a3 < 0 || a3 > 300)
				return "invalid-params";
			break;
		case ScriptEventIndex::Teleport:
			if (args_size < 6 * 8)
				return "malformed-size";
			if (args[4] < 0 || args[4] > 255 || args[5] < 0 || args[5] > 255)
				return "invalid-params";
			break;
		case ScriptEventIndex::SendToLocation:
			if (args_size < 6 * 8)
				return "malformed-size";
			if (args[3] < 0 || args[3] > 255 || args[4] < 0 || args[4] > 255)
				return "invalid-params";
			break;
		case ScriptEventIndex::MCTeleport:
			if (args_size < 5 * 8)
				return "malformed-size";
			if (args[4] < 0 || args[4] > 32)
				return "invalid-params";
			break;
		default:
			break;
		}

		return nullptr;
	}

	// [DOG] 防护策略：同一发送者 + 同一事件 1 秒内超过 20 条视为刷屏。
	// 只拦截，不做自动拉黑（免费线不引入自动反制）。
	static bool ScriptEventRateLimited(int sender_id, std::uint32_t index)
	{
		struct Slot
		{
			std::uint64_t key;
			std::uint32_t window_start;
			int count;
		};

		static Slot slots[64]{};
		const auto key = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(sender_id)) << 32) | index;
		const auto now = static_cast<std::uint32_t>(GetTickCount());

		Slot* slot = nullptr;
		for (auto& candidate : slots)
		{
			if (candidate.key == key)
			{
				slot = &candidate;
				break;
			}
		}
		if (!slot)
		{
			for (auto& candidate : slots)
			{
				if (candidate.key == 0)
				{
					slot = &candidate;
					break;
				}
			}
		}
		if (!slot)
			slot = &slots[key % 64];

		if (slot->key != key)
		{
			slot->key          = key;
			slot->window_start = now;
			slot->count        = 0;
		}

		if (now - slot->window_start >= 1000)
		{
			slot->window_start = now;
			slot->count        = 0;
		}

		return ++slot->count > 20;
	}

	// [DOG] 防护策略：踢人/崩溃类属于确定性攻击，即使对方是好友或白名单也照拦。
	static bool IsHostileCategory(const char* name)
	{
		static const std::unordered_set<std::string_view> s_Hostile = {
		    "CeoKick",
		    "KickFromInterior",
		    "VehicleKick",
		    "NetworkBail",
		    "Crash",
		    "NotificationCrash",
		};
		return s_Hostile.contains(name);
	}

		static bool IsProtectionMasterEnabled()
	{
		static auto cmd = Commands::GetCommand<BoolCommand>("scripteventprotection"_J);
		return !cmd || cmd->GetState();
	}

	static const char* LocalizeEventName(const char* name)
	{
		static const std::unordered_map<std::string_view, std::string_view> s_Names = {
		    {"CeoMoney", "CEO 工资"},
		    {"CeoBan", "CEO 玩法禁用"},
		    {"CeoKick", "CEO 踢出"},
		    {"Crash", "崩溃攻击"},
		    {"NotificationCrash", "通知崩溃"},
		    {"SoundSpam", "声音轰炸"},
		    {"NetworkBail", "强制断线"},
		    {"KickFromInterior", "室内踢出"},
		    {"InteriorControl", "室内控制攻击"},
		    {"VehicleKick", "踢出载具"},
		    {"TSECommand", "TSE 工具命令"},
		    {"Fake Money Notification", "假金钱通知"},
		    {"SendTextLabelSMS", "假短信"},
		    {"Bounty", "赏金骚扰"},
		    {"Notification", "假通知"},
		    {"GtaBanner", "假横幅"},
		    {"PersonalVehicle", "损毁个人载具"},
		    {"ClearWantedLevel", "清除通缉"},
		    {"RemoteOffradar", "强制关闭雷达"},
		    {"Spectate", "强制观战"},
		    {"ForceMission", "强制任务"},
		    {"StartActivity", "强制活动"},
		    {"StartScript", "强制启动脚本"},
		    {"MarkPlayerAsBeast", "变成野兽"},
		    {"RequestRandomEvent", "随机事件骚扰"},
		    {"Collectible", "塞收集品"},
		    {"Remote Teleport", "强制传送"},
		    {"TriggerCEORaid", "触发 CEO 突袭"},
		    {"SetSkydiveCompleted", "强制标记挑战"},
		};

		if (auto it = s_Names.find(name); it != s_Names.end())
			return it->second.data();

		return name;
	}

	static bool BlockEvent(Player player, const char* name)
	{
		if (!IsProtectionMasterEnabled())
			return false;

		const auto rid = player.GetRID();
		const bool blacklisted = Features::IsRidBlacklisted(rid);

		if (!blacklisted)
		{
			if (Features::IsRidWhitelisted(rid) && !IsHostileCategory(name))
				return false;

			if (!Features::IsProtectionCategoryEnabled(name))
				return false;
		}

		static std::unordered_map<uint64_t, std::chrono::steady_clock::time_point> s_LastNotify;

		const auto key = (static_cast<uint64_t>(player.GetId()) << 32) | Joaat(name);
		const auto now = std::chrono::steady_clock::now();

		auto it = s_LastNotify.find(key);
		if (it != s_LastNotify.end() && now - it->second < std::chrono::seconds(5))
			return true;

		s_LastNotify[key] = now;

		Features::PushProtectionLog(player.GetName(), player.GetId(), rid, LocalizeEventName(name), Joaat(name));

		Notifications::Show("脚本事件防护", "已拦截 '" + std::string(LocalizeEventName(name)) + "' 来自 " + player.GetName(), NotificationType::Warning);

		if (Features::IsProtectionLogOnly() && !blacklisted)
			return false;

		return true;
	}


	static bool CheckLuaScripts(Player player, CScriptedGameEvent& event)
	{
		return LuaManager::DispatchEvent(MenuEvent::ScriptedGameEventReceived, [player, &event](lua_State* state)
		{
			Lua::CreateObject<YimMenu::Player>(state, player);

			lua_newtable(state);
			auto length = event.m_ArgsSize / 8;
			for (int i = 0; i < length; i++)
			{
				lua_pushinteger(state, i == 0 ? (ptrdiff_t)(int)event.m_Args[i] : event.m_Args[i]);
				lua_rawseti(state, -2, i + 1);
			}

			return 2;
		}, true);
	}

	bool Network::HandleScriptedGameEvent(Player player, CScriptedGameEvent& event)
	{
		// [DOG] m_ArgsSize 单位是「字节」（Deserialize 用 ReadArrayBytes）。
		// 小于一个 SCRIPT_EVENT 头 → 取 EventIndex 会读到结构体外；
		// 大于 54 个 qword → 后面的 Lua 表 / 结构体访问都会越界。
		if (event.m_ArgsSize < sizeof(SCRIPT_EVENT) || event.m_ArgsSize > sizeof(event.m_Args))
		{
			if (ShouldLogMalformedScriptEvent())
				LOGF(WARNING, "Blocked malformed scripted event (args {} bytes) from {}", event.m_ArgsSize, player.GetName());
			return false;
		}

		SCRIPT_EVENT* script_event = reinterpret_cast<SCRIPT_EVENT*>(event.m_Args);
		const auto event_index     = static_cast<std::uint32_t>(script_event->GetEventIndex());

		// [DOG] 防护策略：按事件类型校验最小载荷与关键参数范围。
		if (const char* reason = ValidateScriptEventArgs(event_index, event.m_ArgsSize))
		{
			if (ShouldLogMalformedScriptEvent())
				LOGF(WARNING, "Blocked scripted event 0x{:X} ({} bytes, {}) from {}", event_index, event.m_ArgsSize, reason, player.GetName());
			return false;
		}

		if (const char* reason = ValidateScriptEventParams(event_index, event.m_Args, event.m_ArgsSize))
		{
			if (ShouldLogMalformedScriptEvent())
				LOGF(WARNING, "Blocked scripted event 0x{:X} ({} bytes, {}) from {}", event_index, event.m_ArgsSize, reason, player.GetName());
			return false;
		}

		// [DOG] 防护策略：同一发送者同一事件刷屏先拦（1 秒 > 20 条）。
		if (ScriptEventRateLimited(player.GetId(), event_index))
		{
			if (ShouldLogMalformedScriptEvent())
				LOGF(WARNING, "Blocked scripted event flood 0x{:X} from {}", event_index, player.GetName());
			return false;
		}

		if (!CheckLuaScripts(player, event))
			return false;

		switch (static_cast<ScriptEventIndex>(event_index))
		{
		case ScriptEventIndex::Bounty:
		{
			SCRIPT_EVENT_BOUNTY* bounty = static_cast<SCRIPT_EVENT_BOUNTY*>(script_event);

			if (event.m_ArgsSize != SCRIPT_EVENT_BOUNTY::GetSize())
			{
				//player.AddDetection();
				return false;
			}

			if (bounty->Target == Self::GetPlayer().GetId())
			{
				BlockEvent(player, "Bounty");
				return false;
			}

			break;
		}
		case ScriptEventIndex::SendTextLabelSMS:
		{
			BlockEvent(player, "SendTextLabelSMS");
			return false;
		}
		case ScriptEventIndex::CeoKick:
		{
			if (player.GetId() != GPBD_FM_3::Get()->Entries[Self::GetPlayer().GetId()].BossGoon.Boss)
			{
				BlockEvent(player, "CeoKick");
				return false;
			}

			break;
		}
		case ScriptEventIndex::InteriorControl:
		{
			SCRIPT_EVENT_SEND_TO_INTERIOR* interior_control = static_cast<SCRIPT_EVENT_SEND_TO_INTERIOR*>(script_event);

			if (interior_control->Interior < 0 || interior_control->Interior >= static_cast<int>(eSimpleInteriorIndex::SIMPLE_INTERIOR_MAX)) // the upper bound will change after an update
			{
				// null function kick
				BlockEvent(player, "InteriorControl");
				return false;
			}

			if (!interior_control->GoonsOnly)
			{
				// send to interior
				BlockEvent(player, "InteriorControl");
				return false;
			}

			break;
		}
		case ScriptEventIndex::CeoMoney:
		{
			if (player.GetId() != GPBD_FM_3::Get()->Entries[Self::GetPlayer().GetId()].BossGoon.Boss && BlockEvent(player, "CeoMoney"))
				return false;

			break;
		}
		case ScriptEventIndex::CeoBan:
		{
			if (BlockEvent(player, "CeoBan"))
				return false;
			break;
		}
		case ScriptEventIndex::Crash:
		case ScriptEventIndex::Crash2:
		case ScriptEventIndex::Crash3:
		{
			if (BlockEvent(player, "Crash"))
				return false;
			break;
		}
		case ScriptEventIndex::NotificationCrash1:
		case ScriptEventIndex::NotificationCrash2:
		{
			if (BlockEvent(player, "NotificationCrash"))
				return false;
			break;
		}
		case ScriptEventIndex::SoundSpam:
		{
			if (BlockEvent(player, "SoundSpam"))
				return false;
			break;
		}
		case ScriptEventIndex::NetworkBail:
		{
			if (BlockEvent(player, "NetworkBail"))
				return false;
			break;
		}
		case ScriptEventIndex::KickFromInterior:
		{
			if (BlockEvent(player, "KickFromInterior"))
				return false;
			break;
		}
		case ScriptEventIndex::VehicleKick:
		{
			if (BlockEvent(player, "VehicleKick"))
				return false;
			break;
		}
		case ScriptEventIndex::TSECommand:
		case ScriptEventIndex::TSECommandRotateCam:
		case ScriptEventIndex::TSECommandSound:
		case ScriptEventIndex::TSECommandLaunchHeist:
		{
			if (BlockEvent(player, "TSECommand"))
				return false;
			break;
		}
		case ScriptEventIndex::NotificationMoneyBanked:
		case ScriptEventIndex::NotificationMoneyRemoved:
		case ScriptEventIndex::NotificationMoneyStolen:
		{
			if (BlockEvent(player, "Fake Money Notification"))
				return false;
			break;
		}
		case ScriptEventIndex::Notification:
		{
			if (BlockEvent(player, "Notification"))
				return false;
			break;
		}
		case ScriptEventIndex::GtaBanner:
		{
			if (BlockEvent(player, "GtaBanner"))
				return false;
			break;
		}
		case ScriptEventIndex::DestroyPersonalVehicle:
		case ScriptEventIndex::PersonalVehicleDestroyed:
		{
			if (BlockEvent(player, "PersonalVehicle"))
				return false;
			break;
		}
		case ScriptEventIndex::ClearWantedLevel:
		{
			if (BlockEvent(player, "ClearWantedLevel"))
				return false;
			break;
		}
		case ScriptEventIndex::RemoteOffradar:
		{
			if (BlockEvent(player, "RemoteOffradar"))
				return false;
			break;
		}
		case ScriptEventIndex::Spectate:
		{
			if (BlockEvent(player, "Spectate"))
				return false;
			break;
		}
		case ScriptEventIndex::ForceMission:
		{
			if (BlockEvent(player, "ForceMission"))
				return false;
			break;
		}
		case ScriptEventIndex::StartActivity:
		{
			if (BlockEvent(player, "StartActivity"))
				return false;
			break;
		}
		case ScriptEventIndex::StartScriptBegin:
		case ScriptEventIndex::StartScriptProceed:
		{
			if (BlockEvent(player, "StartScript"))
				return false;
			break;
		}
		case ScriptEventIndex::MarkPlayerAsBeast:
		{
			if (BlockEvent(player, "MarkPlayerAsBeast"))
				return false;
			break;
		}
		case ScriptEventIndex::RequestRandomEvent:
		{
			if (BlockEvent(player, "RequestRandomEvent"))
				return false;
			break;
		}
		case ScriptEventIndex::GiveCollectible:
		{
			if (BlockEvent(player, "Collectible"))
				return false;
			break;
		}
		case ScriptEventIndex::Teleport:
		case ScriptEventIndex::MCTeleport:
		case ScriptEventIndex::TeleportToWarehouse:
		case ScriptEventIndex::SendToLocation:
		case ScriptEventIndex::SendToCayoPerico:
		case ScriptEventIndex::SendToCutscene:
		{
			if (BlockEvent(player, "Remote Teleport"))
				return false;
			break;
		}
		case ScriptEventIndex::TriggerCEORaid:
		{
			if (BlockEvent(player, "TriggerCEORaid"))
				return false;
			break;
		}
		case ScriptEventIndex::SetSkydiveCompleted:
		{
			if (BlockEvent(player, "SetSkydiveCompleted"))
				return false;
			break;
		}
		default:
			break;
		}

		return true;
	}
}
