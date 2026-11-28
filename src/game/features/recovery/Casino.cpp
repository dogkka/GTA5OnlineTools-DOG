#include "core/commands/LoopedCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "game/gta/ScriptLocal.hpp"
#include "game/gta/Stats.hpp"
#include "game/backend/Tunables.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "game/gta/Scripts.hpp"

#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <chrono>
#include <ctime>
#include <set>

namespace YimMenu::Features
{
	namespace
	{
		// 老虎机随机结果表（Enhanced 当前版本：Local_1381.f_1[][]，共 194 项）
		// [DOG 2026-10-13 实机内存核对] raw m_Stack 索引：基址 1381，条目 3..196（绝对 1384..1577），
		// 标记格 1448/1513（= 1381+67 / +132，值恒为 64）跳过；值域 0..7，全部写 6 = 必中。
		// 注意：上游 YimMenuV2 的 1357 / 黑名单{9,21,22,87,152} 在本构建不正确（该区间全是普通值）。
		constexpr int kSlotsResultsTable = 1381;
		constexpr int kSlotsFirstIndex   = 3;
		constexpr int kSlotsLastIndex    = 196;
		constexpr int kSlotsWinValue     = 6;
		constexpr int kSlotsLoseValue    = 0;

		// 这两项被游戏脚本用作特殊标记，不参与改写
		bool IsSkippedSlotIndex(int index)
		{
			return index == 67 || index == 132;
		}

		// [DOG] 安全读写（SEH 保护，函数体仅含 POD，无 C++ 展开需求）：
		// 索引越界 / 坏指针只让该次读写失败，不会把游戏带走
		bool SafeReadI32(void* base, int slot, int& out)
		{
			__try
			{
				out = *reinterpret_cast<int*>(reinterpret_cast<std::uintptr_t>(base) + static_cast<std::uintptr_t>(slot) * sizeof(std::uintptr_t));
				return true;
			}
			__except (EXCEPTION_EXECUTE_HANDLER)
			{
				return false;
			}
		}

		bool SafeWriteI32(void* base, int slot, int value)
		{
			__try
			{
				*reinterpret_cast<int*>(reinterpret_cast<std::uintptr_t>(base) + static_cast<std::uintptr_t>(slot) * sizeof(std::uintptr_t)) = value;
				return true;
			}
			__except (EXCEPTION_EXECUTE_HANDLER)
			{
				return false;
			}
		}

		bool SafeReadBytes(const void* src, void* dst, std::size_t size)
		{
			__try
			{
				std::memcpy(dst, src, size);
				return true;
			}
			__except (EXCEPTION_EXECUTE_HANDLER)
			{
				return false;
			}
		}

		// [DOG] 老虎机安全窗口机制（移植自上游 #794）：写表只允许发生在 spin_state ∈ {8, 14}，
		// 错时机写入会冻结游戏 / 让结算交易挂起（「交易失败」源头之一）。
		// [DOG 2026-10-13 实机核对] spin_state 索引 = 1675；待机（坐在机器上）= 27。
		// 窗口放宽为 {8, 14, 27}：27 允许提前打表（坐在机器上即已就绪），8/14 为上游验证过的读取窗口。
		std::atomic<int> g_SlotSpinStateIndex{1675};
		std::atomic<bool> g_SlotSpinStateVerified{true};

		// [DOG] 结果表基准（本地索引，与 kSlotsFirstIndex..kSlotsLastIndex 相加使用）。
		// [DOG 2026-10-13 实机核对] = 1381（该区间实测为 0..7 值域 + 67/132 处 64 标记，确认无误）。
		// <= 0 视为未校准 → 一律禁止写入（保留防线）。
		std::atomic<int> g_SlotTableBase{1381};

		bool IsSlotSpinInSafeWindow()
		{
			if (!g_SlotSpinStateVerified.load(std::memory_order_relaxed))
				return true; // 未定标：不门控（旧行为）
			auto thread = Scripts::FindScriptThread("casino_slots"_J);
			if (!thread || !thread->m_Stack)
				return false;
			int state = 0;
			if (!SafeReadI32(thread->m_Stack, g_SlotSpinStateIndex.load(std::memory_order_relaxed), state))
				return false;
			// 27 = 坐在机器上待机（写表提前就绪）；8/14 = 上游验证过的读取安全窗口
			return state == 8 || state == 14 || state == 27;
		}

		// [DOG 2026-10-13] 赌场限制绕过（配方来源：上游 PR#418「Bypass Casino Bans」+ Samurai 脚本现行实现）
		// ① 清零 8 项赌场统计：绕过「每日赢额上限 / 冷却」→ 解除「暂时无法使用此功能」
		//    （实机实测：WON_GD 打到 5,000,000 = VC_CASINO_CHIP_MAX_WIN_DAILY 时被锁）
		// ② 放开幸运轮盘：附加次数开关 + 每日 99 次；日赢上限抬高 / 冷却归零
		//    （增强版 tunable 缓存已核对：VC_LUCKY_WHEEL_*、VC_CASINO_CHIP_MAX_WIN_* 均存在）
		void ResetCasinoRestrictions()
		{
			Stats::SetInt("MPPLY_CASINO_CHIPS_WON_GD", 0);
			Stats::SetInt("MPPLY_CASINO_CHIPS_WONTIM", 0);
			Stats::SetInt("MPPLY_CASINO_GMBLNG_GD", 0);
			Stats::SetInt("MPPLY_CASINO_BAN_TIME", 0);
			Stats::SetInt("MPPLY_CASINO_CHIPS_PURTIM", 0);
			Stats::SetInt("MPPLY_CASINO_CHIPS_PUR_GD", 0);
			Stats::SetInt("MPPLY_CASINO_CHIPS_SOLD", 0);
			Stats::SetInt("MPPLY_CASINO_CHIPS_SELTIM", 0);

			// [DOG 2026-10-13] 幸运轮盘每日冷却：转一次后游戏把 usage 写成「now + 86400」，
			// 判定为「now > usage 时间戳」才放行（源：casino_lucky_wheel 反编译 func_25/func_140，
			// 双时间戳 MPPLY_/VW_ 都要清）。此前绕过清单漏了这两项 → 转盘始终锁 24h。
			Stats::SetInt("MPPLY_LUCKY_WHEEL_USAGE", 0);
			Stats::SetInt("VW_LUCKY_WHEEL_USAGE", 0);

			// [DOG 2026-10-13 实机定案] 冷却的「真身」是角色统计编号 8352：
			// casino_lucky_wheel 反编译 func_23 = STATS::_GET_STAT_HASH_FOR_CHARACTER_STAT(0, 8352, 角色)，
			// 游戏读的就是这个编号映射出的真实哈希（≠ 按名字写的 MPPLY_/VW_ 项）。
			// 经原生换算出哈希后直接清零（两个角色槽都清；实机读回验证 val=0）。
			for (const int charSlot : {0, 1})
			{
				if (const Hash wheelUsageStat = STATS::_GET_STAT_HASH_FOR_CHARACTER_STAT(0, 8352, charSlot); wheelUsageStat != 0)
					STATS::STAT_SET_INT(wheelUsageStat, 0, TRUE);
			}

			static Tunable s_WheelExtraSpins("VC_LUCKY_WHEEL_ADDITIONAL_SPINS_ENABLE"_J);
			static Tunable s_WheelSpinsPerDay("VC_LUCKY_WHEEL_NUM_SPINS_PER_DAY"_J);
			static Tunable s_MaxWinDaily("VC_CASINO_CHIP_MAX_WIN_DAILY"_J);
			static Tunable s_WinLossCooldown("VC_CASINO_CHIP_MAX_WIN_LOSS_COOLDOWN"_J);
			static Tunable s_CasinoDisableWheel("VC_CASINO_DISABLE_WHEEL"_J);

			if (s_WheelExtraSpins.IsReady() && s_WheelSpinsPerDay.IsReady())
			{
				s_WheelExtraSpins.Set<int>(1);
				s_WheelSpinsPerDay.Set<int>(99);
			}
			if (s_MaxWinDaily.IsReady())
				s_MaxWinDaily.Set<int>(999999999);
			if (s_WinLossCooldown.IsReady())
				s_WinLossCooldown.Set<int>(0);
			if (s_CasinoDisableWheel.IsReady())
				s_CasinoDisableWheel.Set<int>(0);

			// 远端诊断：每 60 秒落一条日志
			static int64_t s_LastLogMs = 0;
			const int64_t now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
			if (now_ms - s_LastLogMs > 60000)
			{
				s_LastLogMs = now_ms;
				LOG(INFO) << "[赌场绕过] 已重置统计（含轮盘冷却时间戳）+ 轮盘 99 次/天 + 日赢上限已抬高";
			}
		}

		// 幸运转盘状态本地变量（Enhanced 当前版本：Local_311.f_14 = 奖品，Local_311.f_45 = 奖品状态）
		constexpr int kWheelBase        = 311;
		constexpr int kWheelPrizeOffset = 14;
		constexpr int kWheelStateOffset = 45;
		constexpr int kWheelStateValue  = 11;

		int WheelPrizeForMode(int mode)
		{
			switch (mode)
			{
			case 1: return 18; // 豪华跑车（当前展台载具）
			case 2: return 11; // 神秘奖品
			case 3: return 19; // $50,000 游戏币
			case 4: return 15; // 25,000 筹码
			case 5: return 17; // 15,000 声望
			case 6: return 4;  // 折扣券
			case 7: return 8;  // 衣服
			default: return -1;
			}
		}
	}

	// ============================ 赌场限制绕过（连赢防锁） ============================
	// 持续重置赌场输赢统计 + 抬高每日赢额上限 + 放开幸运轮盘每日次数（配方来源：上游 PR#418 + Samurai）
	class CasinoBypassRestrictions : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		virtual void OnTick() override
		{
			ResetCasinoRestrictions();
		}
	};

	// ============================ 老虎机控制 ============================
	class CasinoManipulateRigSlotMachines : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		virtual void OnTick() override
		{
			// [DOG] 「必中」开启时自动绕过赌场每日限制（连赢不再触发「暂时无法使用此功能」）
			ResetCasinoRestrictions();

			// [DOG] 结果表基准（2026-10-13 实机核对 = 1381）；<=0 视为未校准禁止写入（保留防线）
			const int table_base = g_SlotTableBase.load(std::memory_order_relaxed);
			if (table_base <= 0)
				return;

			auto mode_cmd  = Commands::GetCommand<ListCommand>("casinoslotmode"_J);
			const int mode = mode_cmd ? mode_cmd->GetState() : 0;
			const int desired = (mode == 1) ? kSlotsLoseValue : kSlotsWinValue;

			if (!Scripts::SafeToModifyFreemodeBroadcastGlobals() || !SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("casino_slots"_J))
				return;

			auto thread = Scripts::FindScriptThread("casino_slots"_J);
			if (!thread || !thread->m_Stack)
				return;

			Player casinoSlotsScriptHostPlayer = NETWORK::NETWORK_GET_HOST_OF_SCRIPT("casino_slots", -1, 0);
			if (casinoSlotsScriptHostPlayer.GetId() != Self::GetPlayer().GetId())
				Scripts::ForceScriptHost(thread);

			bool needs_run = false;
			for (int slots_iter = kSlotsFirstIndex; slots_iter <= kSlotsLastIndex; ++slots_iter)
			{
				if (IsSkippedSlotIndex(slots_iter))
					continue;

				int value = 0;
				if (SafeReadI32(thread->m_Stack, table_base + slots_iter, value) && value != desired)
				{
					needs_run = true;
					break;
				}
			}

			if (!needs_run)
				return;

			// [DOG] #794：写表必须在 spin_state 安全窗口内（错时机写入会冻结/挂起结算）
			if (!IsSlotSpinInSafeWindow())
				return;

			for (int slots_iter = kSlotsFirstIndex; slots_iter <= kSlotsLastIndex; ++slots_iter)
			{
				if (!IsSkippedSlotIndex(slots_iter))
					SafeWriteI32(thread->m_Stack, table_base + slots_iter, desired);
			}

			// [DOG] 现场诊断：写入成功落一条日志（5 秒最多一条），便于远端核对生效情况
			{
				static int64_t s_LastRigLogMs = 0;
				const int64_t now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
				if (now_ms - s_LastRigLogMs > 5000)
				{
					s_LastRigLogMs = now_ms;
					int st = 0;
					SafeReadI32(thread->m_Stack, g_SlotSpinStateIndex.load(std::memory_order_relaxed), st);
					LOG(INFO) << std::format("[槽机] 结果表已写入（值={}）state={}", desired, st);
				}
			}
		}

		virtual void OnDisable() override
		{
			const int table_base = g_SlotTableBase.load(std::memory_order_relaxed);
			if (table_base <= 0)
				return;

			if (!Scripts::SafeToModifyFreemodeBroadcastGlobals() || !SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("casino_slots"_J))
				return;

			auto thread = Scripts::FindScriptThread("casino_slots"_J);
			if (!thread || !thread->m_Stack)
				return;

			Player casinoSlotsScriptHostPlayer = NETWORK::NETWORK_GET_HOST_OF_SCRIPT("casino_slots", -1, 0);
			if (casinoSlotsScriptHostPlayer.GetId() != Self::GetPlayer().GetId())
				Scripts::ForceScriptHost(thread);

			// 仅当整张表仍是刚被改写过的状态时才复原（全部相同值 = 我们改的）
			int first_value = -1;
			bool rigged     = true;
			for (int slots_iter = kSlotsFirstIndex; slots_iter <= kSlotsLastIndex; ++slots_iter)
			{
				if (IsSkippedSlotIndex(slots_iter))
					continue;

				int value = 0;
				if (!SafeReadI32(thread->m_Stack, table_base + slots_iter, value))
				{
					rigged = false;
					break;
				}
				if (first_value < 0)
					first_value = value;
				else if (value != first_value)
				{
					rigged = false;
					break;
				}
			}

			if (!rigged || (first_value != kSlotsWinValue && first_value != kSlotsLoseValue))
				return;

			// [DOG] #794：还原也要等安全窗口（disable 时错时机写表 = 游戏冻结，issue #791/#794）
			{
				int waits = 0;
				while (!IsSlotSpinInSafeWindow() && waits < 600)
				{
					if (!Scripts::FindScriptThread("casino_slots"_J))
						break;
					ScriptMgr::Yield(16ms);
					++waits;
				}
				if (g_SlotSpinStateVerified.load(std::memory_order_relaxed))
					LOG(INFO) << "[槽机] 还原前安全窗口等待 " << (waits * 16) << "ms";
			}

			// 等待期间脚本可能重启：重新取线程
			thread = Scripts::FindScriptThread("casino_slots"_J);
			if (!thread || !thread->m_Stack)
				return;

			std::srand(static_cast<unsigned int>(std::time(nullptr)));
			for (int slots_iter = kSlotsFirstIndex; slots_iter <= kSlotsLastIndex; ++slots_iter)
			{
				if (!IsSkippedSlotIndex(slots_iter))
					SafeWriteI32(thread->m_Stack, table_base + slots_iter, std::rand() % 8); // [DOG 2026-10-13] 实机值域核对：0..7（表区实测仅 0..7 与标记 64）
			}
		}
	};

	// ============================ 幸运转盘控制（一次性触发） ============================
	// 重要：禁止改回「循环持续写入」！casino_lucky_wheel 脚本的 case 11 一旦被写入即进入结算路径
	//（声望档直接 +15000 RP；依据增强版反编译 casino_lucky_wheel.c：case 11 → func_189 → func_1032 → func_206），
	// 每 tick 强写 prize + state=11 会被脚本反复结算 → 无限发奖、等级暴涨。
	// 社区做法（UltimateMenu 等）均为「点击一次、写入一次」。
	class CasinoLuckyWheelPrize : public Command
	{
		using Command::Command;

		int64_t m_LastCallMs = 0;

		static const char* PrizeName(int mode)
		{
			switch (mode)
			{
			case 1: return "豪华跑车（展台载具）";
			case 2: return "神秘奖品";
			case 3: return "5万游戏币";
			case 4: return "2.5万筹码";
			case 5: return "1.5万声望";
			case 6: return "折扣券";
			case 7: return "衣服";
			default: return "未选择";
			}
		}

		virtual void OnCall() override
		{
			auto prize_cmd  = Commands::GetCommand<ListCommand>("casinoluckywheelprize"_J);
			const int mode  = prize_cmd ? prize_cmd->GetState() : 0;
			const int prize = WheelPrizeForMode(mode);
			if (prize < 0)
			{
				Notifications::Show("幸运转盘", "请先在上方「转盘奖品」中选择一个奖品。", NotificationType::Warning);
				return;
			}

			// 防连点：每次点击 = 一次真实结算，3 秒内重复点击直接忽略（仅在写入成功后开始计时）
			const int64_t now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
			if (m_LastCallMs != 0 && now_ms - m_LastCallMs < 3000)
				return;

			if (!Scripts::SafeToModifyFreemodeBroadcastGlobals() || !SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("casino_lucky_wheel"_J))
			{
				Notifications::Show("幸运转盘", "未检测到转盘脚本——请先走到赌场幸运转盘旁，再点击结算。", NotificationType::Warning);
				return;
			}

			int* prize_local = ScriptLocal("casino_lucky_wheel"_J, kWheelBase + kWheelPrizeOffset).As<int*>();
			int* state_local = ScriptLocal("casino_lucky_wheel"_J, kWheelBase + kWheelStateOffset).As<int*>();
			if (!prize_local || !state_local)
			{
				Notifications::Show("幸运转盘", "转盘状态读取失败，请稍后重试。", NotificationType::Error);
				return;
			}

			// 一次性写入 prize + state=11，写后即止（绝不循环）
			*prize_local = prize;
			*state_local = kWheelStateValue;
			m_LastCallMs = now_ms;

			Notifications::Show("幸运转盘", std::string("已结算：「") + PrizeName(mode) + "」。每次点击结算一次并进入每日冷却；请勿连点（有被举报风险）。", NotificationType::Success);
		}
	};

	// ============================ 转盘必中（指定奖品） ============================
	// [DOG 2026-10-13 实机验证] 真实转动的奖励判定读「奖品槽」local（kWheelBase + kWheelPrizeOffset = 325）；
	// 开启后每帧钉住所选槽位 → 无论轮盘动画停在哪，奖励都按所选发放
	//（实机连转验证：钉 19 → 全部结算 $50,000；选择其他奖品同理）。
	class CasinoWheelRig : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		virtual void OnTick() override
		{
			auto mode_cmd = Commands::GetCommand<ListCommand>("casinoluckywheelprize"_J);
			const int mode = mode_cmd ? mode_cmd->GetState() : 0;
			const int prize = WheelPrizeForMode(mode);
			if (prize < 0)
				return;

			if (!SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("casino_lucky_wheel"_J))
				return;

			auto thread = Scripts::FindScriptThread("casino_lucky_wheel"_J);
			if (!thread || !thread->m_Stack)
				return;

			SafeWriteI32(thread->m_Stack, kWheelBase + kWheelPrizeOffset, prize);
		}
	};

	// ============================ 研发工具：老虎机探针 v2（全栈扫描版） ============================
	// [DOG] 实机定标：① 线程身份（名称/哈希/栈大小）② 探测真实可读边界（SEH 逐格，防 AV）
	// ③ 16×500ms 全栈 diff —— 自动找 spin_state（曾出现 8/14 且变化）与结果表（长 [3,9] 连段 + 成片变化区）
	// 用法：走到赌场老虎机旁点一下，然后在 8 秒内坐进机器转 2~3 次；数据写入 cout.log（搜「槽机探针v2」）
	class CasinoSlotsProbe final : public Command
	{
	public:
		using Command::Command;

		void OnCall() override
		{
			auto thread = Scripts::FindScriptThread("casino_slots"_J);
			if (!thread || !thread->m_Stack)
			{
				Notifications::Show("老虎机探针", "未检测到 casino_slots 脚本（或栈指针无效）——请先走到赌场再点。", NotificationType::Warning);
				return;
			}

			char script_name[65]{};
			if (!SafeReadBytes(thread->m_ScriptName, script_name, 64))
				strcpy_s(script_name, "(读取失败)");
			const int raw_size = static_cast<int>(thread->m_Context.m_StackSize);
			LOG(INFO) << std::format("[槽机探针v2] 线程身份: name={} hash=0x{:X} stack=0x{:X} StackSize(原值)={} （字节假设={}格 / 单位假设={}格）",
			    script_name, thread->m_ScriptHash, reinterpret_cast<std::uintptr_t>(thread->m_Stack), raw_size, raw_size / 8, raw_size);

			int probe_value = 0;
			int readable     = 0;
			while (readable < 8192 && SafeReadI32(thread->m_Stack, readable, probe_value))
				++readable;
			LOG(INFO) << std::format("[槽机探针v2] 连续可读格数: {}（首故障格 {}）", readable, readable);

			if (readable < 64)
			{
				Notifications::Show("老虎机探针", "脚本栈不可读，已中止。", NotificationType::Error);
				return;
			}
			const int scan_max = std::min(readable, 4096);

			Notifications::Show("老虎机探针", "开始采样（约 8 秒）：请坐进老虎机转 2~3 次；数据写入 cout.log。", NotificationType::Info);

			std::vector<int> prev(scan_max, 0);
			std::vector<int> cur(scan_max, 0);
			std::set<int> window_slots;  // 曾出现 8/14
			std::set<int> changed_slots; // 曾经变化
			for (int s = 0; s < scan_max; ++s)
			{
				int v = 0;
				if (SafeReadI32(thread->m_Stack, s, v))
					prev[s] = v;
			}

			for (int sample = 0; sample < 16; ++sample)
			{
				if (!Scripts::FindScriptThread("casino_slots"_J))
				{
					LOG(INFO) << std::format("[槽机探针v2] 脚本结束，采样中止（sample={}）", sample);
					break;
				}

				int ok_count = 0;
				for (int s = 0; s < scan_max; ++s)
				{
					int v = 0;
					if (SafeReadI32(thread->m_Stack, s, v))
					{
						cur[s] = v;
						++ok_count;
						if (v == 8 || v == 14)
							window_slots.insert(s);
					}
					else
					{
						cur[s] = prev[s];
					}
				}

				std::string line = std::format("[槽机探针v2 {:02}] ok={}", sample, ok_count);
				if (sample == 0)
				{
					std::string head;
					for (int s = 0; s < 24 && s < scan_max; ++s)
						head += std::format("{}:{} ", s, cur[s]);
					line += " raw[0..23]: " + head;
				}

				int changes = 0;
				std::string detail;
				for (int s = 0; s < scan_max; ++s)
				{
					if (cur[s] != prev[s])
					{
						++changes;
						changed_slots.insert(s);
						if (changes <= 120 && detail.size() < 3500)
							detail += std::format("[{}]{}->{} ", s, prev[s], cur[s]);
					}
				}
				line += std::format(" | 变化={} {}", changes, detail);

				// [DOG] 每帧顺带扫 [3,9] 连段（≥16）——转动瞬间的结果表写入要即时抓住
				{
					int run_start2 = -1, run_len2 = 0, runs2 = 0;
					std::string fnd;
					for (int s = 0; s < scan_max; ++s)
					{
						const bool valid = cur[s] >= 3 && cur[s] <= 9;
						if (valid)
						{
							if (run_start2 < 0)
							{
								run_start2 = s;
								run_len2   = 1;
							}
							else
								++run_len2;
						}
						else if (run_start2 >= 0)
						{
							if (run_len2 >= 16 && ++runs2 <= 6)
								fnd += std::format("[{}+{}] ", run_start2, run_len2);
							run_start2 = -1;
							run_len2   = 0;
						}
					}
					if (run_start2 >= 0 && run_len2 >= 16 && ++runs2 <= 6)
						fnd += std::format("[{}+{}] ", run_start2, run_len2);
					if (runs2)
						line += std::format("| 本帧[3,9]连段: {} 段 {}", runs2, fnd);
				}

				LOG(INFO) << line;

				prev.swap(cur);
				ScriptMgr::Yield(500ms);
			}

			// ——— 汇总：spin_state 定标 ———
			std::string window_line;
			int state_pick = -1;
			for (const int s : window_slots)
			{
				window_line += std::format("{} ", s);
				if (state_pick < 0 && changed_slots.contains(s))
					state_pick = s;
			}
			LOG(INFO) << std::format("[槽机探针v2] 曾现 8/14 的槽: {}", window_line.empty() ? "(无)" : window_line);
			if (state_pick >= 0)
			{
				// [DOG 2026-10-13] 自动定标已停用（会把动画计数器误选为状态变量）。
				// 1675 为实机核对值；探针只输出候选清单供人工参考，不再覆盖全局。
				LOG(INFO) << std::format("[槽机探针v2] spin_state 候选(未应用): 索引 {}", state_pick);
			}
			else
			{
				LOG(INFO) << "[槽机探针v2] spin_state 未定标（未捕捉到 8/14 窗口）";
			}

			// ——— 汇总：[3,9] 结果表候选连段 ———
			int run_start = -1, run_len = 0, best_start = -1, best_len = 0, run_count = 0;
			std::string runs;
			auto flush_run = [&]() {
				if (run_len >= 16)
				{
					++run_count;
					if (run_len > best_len)
					{
						best_len   = run_len;
						best_start = run_start;
					}
					if (run_count <= 8)
						runs += std::format("[{}+{}] ", run_start, run_len);
				}
			};
			for (int s = 0; s < scan_max; ++s)
			{
				const bool valid = prev[s] >= 3 && prev[s] <= 9;
				if (valid)
				{
					if (run_start < 0)
					{
						run_start = s;
						run_len   = 1;
					}
					else
						++run_len;
				}
				else if (run_start >= 0)
				{
					flush_run();
					run_start = -1;
					run_len   = 0;
				}
			}
			if (run_start >= 0)
				flush_run();
			LOG(INFO) << std::format("[槽机探针v2] [3,9] 连段(≥16): {} 段 {}", run_count, runs.empty() ? "(无)" : runs);
			if (best_len >= 100)
			{
				LOG(INFO) << std::format("[槽机探针v2] 结果表候选: 起点={} 长度={}（写入需人工确认后再启用）", best_start, best_len);
				Notifications::Show("老虎机探针", std::format("疑似结果表: 起点 {} 长度 {}", best_start, best_len), NotificationType::Info);
			}

			// ——— 汇总：变化连段（转动时成片更新区）———
			{
				std::vector<int> sorted(changed_slots.begin(), changed_slots.end());
				int cs = -1, cl = 0, cc = 0;
				std::string cstr;
				for (std::size_t i = 0; i < sorted.size(); ++i)
				{
					if (cs >= 0 && sorted[i] == sorted[i - 1] + 1)
						++cl;
					else
					{
						if (cs >= 0 && cl >= 8 && ++cc <= 8)
							cstr += std::format("[{}+{}] ", cs, cl);
						cs = sorted[i];
						cl = 1;
					}
				}
				if (cs >= 0 && cl >= 8 && ++cc <= 8)
					cstr += std::format("[{}+{}] ", cs, cl);
				LOG(INFO) << std::format("[槽机探针v2] 变化连段(≥8): {} 段 {}", cc, cstr.empty() ? "(无)" : cstr);
			}

			Notifications::Show("老虎机探针", "采样完成（数据在 cout.log，搜「槽机探针v2」）。", NotificationType::Success);
		}
	};

	static ListCommand _CasinoSlotMode{"casinoslotmode", "老虎机结果", "选择老虎机结果：必中大奖 / 必输。恢复正常请在关闭上方开关前切回必中大奖。", {{0, "必中大奖"}, {1, "必输"}}, 0};

	static ListCommand _CasinoLuckyWheelPrizeSelect{"casinoluckywheelprize", "转盘奖品", "选择本次要结算的转盘奖品；选好后点下方「结算所选奖品」（需站在赌场转盘旁）。", {{0, "（未选择）"}, {1, "豪华跑车"}, {2, "神秘奖品"}, {3, "5万游戏币"}, {4, "2.5万筹码"}, {5, "1.5万声望"}, {6, "折扣券"}, {7, "衣服"}}, 0};

	static CasinoBypassRestrictions _CasinoBypassRestrictions{"casinobypassbans", "赌场限制绕过（连赢防锁）", "持续重置赌场输赢统计、抬高每日赢额上限并放开幸运轮盘每日次数（99 次/天）：解除「暂时无法使用此功能」限制。建议与「老虎机控制」同开（后者开启时也会自动绕过）。"};
	static CasinoManipulateRigSlotMachines _CasinoManipulateRigSlotMachines{"casinomanipulaterigslotmachines", "老虎机控制", "控制老虎机结果：必中大奖或必输（需在赌场老虎机附近）。开启时自动绕过赌场每日限制。"};
	static CasinoLuckyWheelPrize _CasinoLuckyWheelPrize{"casinoluckywheel", "结算所选奖品", "站在赌场转盘旁点击：按上方所选奖品结算一次。每次点击即一次真实结算（写一次、绝不循环）；请勿连点，连续刷有被举报风险。"};
	static CasinoWheelRig _CasinoWheelRig{"casinowheelrig", "转盘必中（指定奖品）", "开启后去转盘正常按 E 转动：无论轮盘动画停在哪，奖励都按上方「转盘奖品」的选择发放（建议与「赌场限制绕过」同开，冷却自动清零、可连转）。"};
	static CasinoSlotsProbe _CasinoSlotsProbe{"casinoslotsprobe", "老虎机探针（研发）", "全栈扫描定标：线程身份 / 可读边界 / 转动时全栈 diff（自动找状态变量与结果表；写入 cout.log）。"};

	// ============================ 研发工具：老虎机快照 ============================
	// [DOG] 转动后一键快照：记录 spin_state / 三组镜像三联结果数字 / 结算区（3819-3876），
	// 用于「赢 / 输」对比定标（按多把转动的中奖次序做 diff，找出中奖组合）
	class CasinoSlotsSnapshot final : public Command
	{
	public:
		using Command::Command;

		void OnCall() override
		{
			auto thread = Scripts::FindScriptThread("casino_slots"_J);
			if (!thread || !thread->m_Stack)
			{
				Notifications::Show("老虎机快照", "未检测到 casino_slots 脚本。", NotificationType::Warning);
				return;
			}

			Notifications::Show("老虎机快照", "记录 6 帧（约 3 秒）……", NotificationType::Info);

			for (int sample = 0; sample < 6; ++sample)
			{
				if (!Scripts::FindScriptThread("casino_slots"_J))
					break;

				int st = 0, t1[3]{}, t2[3]{}, t3[3]{}, f[3]{}, s[2]{}, v3844 = 0, v3845 = 0;
				SafeReadI32(thread->m_Stack, 1675, st);
				SafeReadI32(thread->m_Stack, 2125, t1[0]);
				SafeReadI32(thread->m_Stack, 2126, t1[1]);
				SafeReadI32(thread->m_Stack, 2127, t1[2]);
				SafeReadI32(thread->m_Stack, 2788, t2[0]);
				SafeReadI32(thread->m_Stack, 2789, t2[1]);
				SafeReadI32(thread->m_Stack, 2790, t2[2]);
				SafeReadI32(thread->m_Stack, 3437, t3[0]);
				SafeReadI32(thread->m_Stack, 3438, t3[1]);
				SafeReadI32(thread->m_Stack, 3439, t3[2]);
				SafeReadI32(thread->m_Stack, 2129, f[0]);
				SafeReadI32(thread->m_Stack, 2130, f[1]);
				SafeReadI32(thread->m_Stack, 2131, f[2]);
				SafeReadI32(thread->m_Stack, 3428, s[0]);
				SafeReadI32(thread->m_Stack, 3431, s[1]);
				SafeReadI32(thread->m_Stack, 3844, v3844);
				SafeReadI32(thread->m_Stack, 3845, v3845);

				std::string settle;
				for (int i = 3819; i <= 3876; ++i)
				{
					int v = 0;
					if (SafeReadI32(thread->m_Stack, i, v))
						settle += std::format("{} ", v);
				}

				LOG(INFO) << std::format("[老虎机快照 {}] st={} T1=[{},{},{}] T2=[{},{},{}] T3=[{},{},{}] F=[{},{},{}] S=[{},{}] v3844={} v3845={} | 3819-3876: {}",
				    sample, st, t1[0], t1[1], t1[2], t2[0], t2[1], t2[2], t3[0], t3[1], t3[2], f[0], f[1], f[2], s[0], s[1], v3844, v3845, settle);

				ScriptMgr::Yield(500ms);
			}

			Notifications::Show("老虎机快照", "已记录（搜 cout.log「老虎机快照」）。", NotificationType::Success);
		}
	};

	static CasinoSlotsSnapshot _CasinoSlotsSnapshot{"casinoslotsnap", "老虎机快照（研发）", "转动后点一次：记录结果数字与结算区（6 帧），供赢/输对比定位中奖组合。"};

	// ============================ 研发工具：老虎机自动快照 ============================
	// [DOG] 开启后免手动：结果三联数字（2125-2127）稳定 1 秒即自动记账一行，
	// v2：同时输出全栈 diff（0..4096）——每把转动变化的全部位置，配合牌面清单自动配对
	class CasinoSlotsAutoSnapshot final : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		int m_Pending[3]{-999999, -999999, -999999};
		int m_Captured[3]{-999998, -999998, -999998};
		std::chrono::steady_clock::time_point m_PendingSince{};
		int m_Count = 0;
		std::vector<int> m_LastStack;
		bool m_HaveStack = false;
		static constexpr int kScanMax = 4096;

		virtual void OnTick() override
		{
			auto thread = Scripts::FindScriptThread("casino_slots"_J);
			if (!thread || !thread->m_Stack)
				return;

			int t[3]{};
			if (!SafeReadI32(thread->m_Stack, 2125, t[0]) || !SafeReadI32(thread->m_Stack, 2126, t[1]) || !SafeReadI32(thread->m_Stack, 2127, t[2]))
				return;

			const auto now = std::chrono::steady_clock::now();
			if (t[0] != m_Pending[0] || t[1] != m_Pending[1] || t[2] != m_Pending[2])
			{
				m_Pending[0] = t[0];
				m_Pending[1] = t[1];
				m_Pending[2] = t[2];
				m_PendingSince = now;
				return;
			}

			// 稳定 1 秒才记账，避免转轮中途反复触发
			if (now - m_PendingSince < 1000ms)
				return;
			if (t[0] == m_Captured[0] && t[1] == m_Captured[1] && t[2] == m_Captured[2])
				return;
			m_Captured[0] = t[0];
			m_Captured[1] = t[1];
			m_Captured[2] = t[2];

			// —— 全栈 diff（首次仅建立基线，不计入把数）——
			std::string diff;
			int changes = 0;
			if (!m_HaveStack)
			{
				m_LastStack.assign(kScanMax, 0);
				for (int s = 0; s < kScanMax; ++s)
				{
					int v = 0;
					if (SafeReadI32(thread->m_Stack, s, v))
						m_LastStack[s] = v;
				}
				m_HaveStack = true;
				LOG(INFO) << std::format("[老虎机基线] T1=[{},{},{}] （后续每把转动输出 diff）", t[0], t[1], t[2]);
				return;
			}

			for (int s = 0; s < kScanMax; ++s)
			{
				int v = 0;
				if (!SafeReadI32(thread->m_Stack, s, v))
					continue;
				if (v != m_LastStack[s])
				{
					++changes;
					if (changes <= 400 && diff.size() < 7000)
						diff += std::format("[{}]{}->{} ", s, m_LastStack[s], v);
					m_LastStack[s] = v;
				}
			}

			++m_Count;

			int st = 0, t2[3]{}, t3[3]{}, f[3]{}, s[2]{}, v3844 = 0, v3845 = 0;
			SafeReadI32(thread->m_Stack, 1675, st);
			SafeReadI32(thread->m_Stack, 2788, t2[0]);
			SafeReadI32(thread->m_Stack, 2789, t2[1]);
			SafeReadI32(thread->m_Stack, 2790, t2[2]);
			SafeReadI32(thread->m_Stack, 3437, t3[0]);
			SafeReadI32(thread->m_Stack, 3438, t3[1]);
			SafeReadI32(thread->m_Stack, 3439, t3[2]);
			SafeReadI32(thread->m_Stack, 2129, f[0]);
			SafeReadI32(thread->m_Stack, 2130, f[1]);
			SafeReadI32(thread->m_Stack, 2131, f[2]);
			SafeReadI32(thread->m_Stack, 3428, s[0]);
			SafeReadI32(thread->m_Stack, 3431, s[1]);
			SafeReadI32(thread->m_Stack, 3844, v3844);
			SafeReadI32(thread->m_Stack, 3845, v3845);

			std::string settle;
			for (int i = 3819; i <= 3876; ++i)
			{
				int v = 0;
				if (SafeReadI32(thread->m_Stack, i, v))
					settle += std::format("{} ", v);
			}

			LOG(INFO) << std::format("[老虎机自动快照v2 #{}] 变化={} T1=[{},{},{}] st={} F=[{},{},{}] S=[{},{}] v3844={} v3845={} | 3819-3876: {} | DIFF: {}",
			    m_Count, changes, t[0], t[1], t[2], st, f[0], f[1], f[2], s[0], s[1], v3844, v3845, settle, diff);
		}
	};

	static CasinoSlotsAutoSnapshot _CasinoSlotsAutoSnapshot{"casinoslotsautosnap", "老虎机自动快照（研发）", "开启后每把转动自动记录结果数据（#序号），配合牌面清单用于赢/输对比。"};
}
