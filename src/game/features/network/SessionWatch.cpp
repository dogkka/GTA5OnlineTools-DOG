#include "SessionWatch.hpp"

#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/logger/Breadcrumbs.hpp"
#include "game/backend/Players.hpp"
#include "game/gta/Network.hpp"
#include "game/gta/Natives.hpp"

#include <cstdio>

namespace YimMenu::Features
{
	namespace
	{
		// 被隔离时的自动应对：仅在用户开启「掉线自动归队」时生效；任务/过渡中不动作；90 秒冷却。
		void MaybeAutoRejoin()
		{
			auto cmd = Commands::GetCommand<BoolCommand>("autorejoin"_J);
			if (!cmd || !cmd->GetState())
				return;

			if (NETWORK::NETWORK_IS_ACTIVITY_SESSION()
			    || SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("maintransition"_J) > 0
			    || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())
				return;

			static std::int64_t lastRejoinMs = 0;
			const auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
			    std::chrono::steady_clock::now().time_since_epoch())
			                       .count();
			if (lastRejoinMs != 0 && nowMs - lastRejoinMs < 90000)
				return;
			lastRejoinMs = nowMs;

			Breadcrumbs::Record("session", "auto-rejoin: find friend");
			LOGF(INFO, "SessionWatch: auto-rejoin triggered (find friend)");
			Network::LaunchJoinType(Network::JoinType::FIND_FRIEND);
		}
	}

	void SessionWatch::RunScript()
	{
		static std::int64_t lastCheckMs = 0;
		static int lastCount = -1;

		while (g_Running)
		{
			ScriptMgr::Yield();

			const auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
			    std::chrono::steady_clock::now().time_since_epoch())
			                       .count();
			if (lastCheckMs != 0 && nowMs - lastCheckMs < 5000)
				continue;
			lastCheckMs = nowMs;

			// 只统计"在线战局"；不在会话时重置基线
			if (!NETWORK::NETWORK_IS_IN_SESSION())
			{
				if (lastCount > 0)
				{
					char detail[Breadcrumbs::kDetailSize];
					std::snprintf(detail, sizeof(detail), "left: players %d", lastCount);
					Breadcrumbs::Record("session", detail);
				}
				lastCount = -1;
				continue;
			}

			const int count = static_cast<int>(Players::GetPlayers().size());

			if (lastCount == -1)
			{
				if (count > 0)
				{
					char detail[Breadcrumbs::kDetailSize];
					std::snprintf(detail, sizeof(detail), "join: players %d", count);
					Breadcrumbs::Record("session", detail);
				}
				lastCount = count;
				continue;
			}

			if (lastCount >= 2 && count <= 1)
			{
				char detail[Breadcrumbs::kDetailSize];
				std::snprintf(detail, sizeof(detail), "isolated: players %d -> %d", lastCount, count);
				Breadcrumbs::Record("session", detail);
				LOGF(INFO, "SessionWatch: {}", detail);
				MaybeAutoRejoin();
			}
			else if (lastCount <= 1 && count >= 2)
			{
				char detail[Breadcrumbs::kDetailSize];
				std::snprintf(detail, sizeof(detail), "recovered: players %d -> %d", lastCount, count);
				Breadcrumbs::Record("session", detail);
			}

			lastCount = count;
		}
	}
}
