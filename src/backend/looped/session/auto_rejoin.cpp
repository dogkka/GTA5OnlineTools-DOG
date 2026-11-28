#include "backend/looped/looped.hpp"
#include "natives.hpp"
#include "util/session.hpp"

namespace big
{
	// [DOG] 掉线自动归队：被隔离/掉出战局（人数 2+ -> 1）后，自动尝试加入好友战局（eSessionType::FIND_FRIEND）。
	// 默认关闭；任务/过渡中不动作；90 秒冷却。
	void looped::session_auto_rejoin()
	{
		if (!g.session.auto_rejoin)
			return;

		if (!*g_pointers->m_gta.m_is_session_started)
			return;

		static std::int64_t s_lastCheckMs = 0;
		static int s_lastCount            = -1;

		const auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
		if (s_lastCheckMs != 0 && now_ms - s_lastCheckMs < 5000)
			return;
		s_lastCheckMs = now_ms;

		// 只统计"在线战局"；任务/过渡中重置基线
		if (!NETWORK::NETWORK_IS_IN_SESSION() || NETWORK::NETWORK_IS_ACTIVITY_SESSION()
		    || SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("maintransition"_J) > 0)
		{
			s_lastCount = -1;
			return;
		}

		const int count = NETWORK::NETWORK_GET_NUM_CONNECTED_PLAYERS();

		if (s_lastCount >= 2 && count <= 1)
		{
			static std::int64_t s_lastRejoinMs = 0;
			if (s_lastRejoinMs == 0 || now_ms - s_lastRejoinMs >= 90000)
			{
				s_lastRejoinMs = now_ms;
				session::join_type(eSessionType::FIND_FRIEND);
			}
		}

		s_lastCount = count;
	}
}
