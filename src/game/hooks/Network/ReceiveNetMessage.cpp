#include "core/hooking/DetourHook.hpp"
#include "core/scripting/LuaManager.hpp"
#include "game/backend/AnticheatBypass.hpp"
#include "game/backend/Players.hpp"
#include "game/frontend/ChatDisplay.hpp"
#include "game/hooks/Hooks.hpp"
#include "game/features/protections/ScriptEventProtection.hpp"
#include "game/gta/Packet.hpp"
#include "game/backend/Self.hpp"
#include "types/network/netEvent.hpp"
#include "types/network/netMessage.hpp"
#include "types/rage/datBitBuffer.hpp"
#include "core/frontend/widgets/imgui_colors.h"

#include <mutex>

namespace YimMenu::Hooks
{
	// [DOG] 恶意包可以高频触发告警：同一类日志 5 秒最多一条，避免刷爆日志/磁盘。
	static bool ShouldLogThrottled(const char* key)
	{
		struct Entry
		{
			const char* key;
			DWORD tick;
		};

		static Entry entries[8]{};
		static std::mutex mutex;

		const DWORD now = GetTickCount();
		std::lock_guard lock(mutex);
		for (auto& entry : entries)
		{
			if (entry.key != key)
				continue;
			if (now - entry.tick < 5000)
				return false;
			entry.tick = now;
			return true;
		}

		for (auto& entry : entries)
		{
			if (entry.key == nullptr)
			{
				entry.key = key;
				entry.tick = now;
				return true;
			}
		}

		return false;
	}

	// [DOG] 防护策略：同一发送者 1 秒内的事件总数限流（主机 120 / 普通 60）。
	bool PackedEventRateLimited(std::uint32_t msg_id, int count, bool host)
	{
		struct Bucket
		{
			DWORD start;
			int count;
		};

		static std::unordered_map<std::uint32_t, Bucket> buckets;
		const DWORD now = GetTickCount();
		auto& bucket    = buckets[msg_id];
		if (bucket.start == 0 || now - bucket.start >= 1000)
		{
			bucket.start = now;
			bucket.count = 0;
		}
		bucket.count += count;
		return bucket.count > (host ? 120 : 60);
	}

	static std::optional<rage::netMessage::Type> ReadType(rage::datBitBuffer& buffer)
	{
		if (buffer.Read<int>(14) != 0x3246)
			return std::nullopt;

		auto extended = buffer.Read<bool>(1);
		return buffer.Read<rage::netMessage::Type>(extended ? 16 : 8);
	}

	void Network::ReceiveNetMessage(void* a1, rage::netConnectionManager* mgr, rage::netEvent* event)
	{
		if (!g_Running)
			return BaseHook::Get<Network::ReceiveNetMessage, DetourHook<decltype(&Network::ReceiveNetMessage)>>()->Original()(a1, mgr, event);

		if (event->GetEventType() != rage::netEvent::Type::FrameReceived)
			return BaseHook::Get<Network::ReceiveNetMessage, DetourHook<decltype(&Network::ReceiveNetMessage)>>()->Original()(a1, mgr, event);

		// TODO: port security ID stuff from V1
		auto fr_evt = reinterpret_cast<rage::netEventFrameReceived*>(event);
		rage::datBitBuffer buffer(fr_evt->m_Data, fr_evt->m_Length, true);

		rage::netMessage::Type type = ReadType(buffer).value_or(rage::netMessage::Type::Invalid);

		switch (type)
		{
		case rage::netMessage::Type::TextMessage:
		{
			auto player = Players::GetByMessageId(fr_evt->m_MsgId);
			if (player)
			{
				char msg[256]{};
				buffer.ReadString(msg, sizeof(msg)); // we don't need the rest

				if (!LuaManager::DispatchEvent(MenuEvent::ChatMessageReceived, [player, msg](lua_State* state){
					lua_pushinteger(state, player.GetId());
					lua_pushstring(state, msg);
					return 2;
				}))
					return;

				ChatDisplay::Show(player.GetName(), msg, ImGui::Colors::LightBlue);
			}
			return; // the game doesn't handle that anyway
		}
		case rage::netMessage::Type::PackedEvents:
		{
			auto player = Players::GetByMessageId(fr_evt->m_MsgId);

			if (!player)
				break;

			uint32_t count = buffer.Read<uint32_t>(5);
			uint32_t buffer_size = buffer.Read<uint32_t>(15);

			if (buffer_size > 7296)
				buffer_size = 7296;

			// [DOG-FREE 2026-11-28] 对方声明的 buffer_size 必须落在包尾之内，
			// 否则 ReadArray 会越过 m_MaxBit 读相邻内存（AV 或把垃圾当事件解析）。
			const int max_bits_available = static_cast<int>(buffer.m_MaxBit) - buffer.m_BitsRead;
			if (static_cast<int>(buffer_size) > max_bits_available)
			{
				if (ShouldLogThrottled("pe-oversize"))
					LOGF(WARNING, "Dropped PackedEvents with oversized buffer ({} > {} bits) from {}", buffer_size, max_bits_available, player.GetName());
				return;
			}

			// [DOG] 防护策略：事件洪泛先拦（防护总开关关闭 / 只记录模式时放行）。
			if (!Features::ShouldBypassScriptEventProtection()
			    && PackedEventRateLimited(fr_evt->m_MsgId, static_cast<int>(count), player.IsHost()))
			{
				if (ShouldLogThrottled("pe-flood"))
					LOGF(WARNING, "Dropped PackedEvents flood ({} events) from {}", count, player.GetName());
				return;
			}

			int remaining = buffer_size;
			bool drop_packed_events = false;

			for (uint32_t packet_index = 0; packet_index < count && remaining >= 39; ++packet_index)
			{
				int bits_read = buffer.m_BitsRead;

				uint16_t event_id = buffer.Read<uint16_t>(7);
				uint32_t event_index = buffer.Read<uint32_t>(9);
				uint32_t event_handled_bits = buffer.Read<uint32_t>(8);
				uint32_t event_data_size = buffer.Read<uint32_t>(15);

				if (buffer.Read<bool>(1))
					buffer.Read<uint32_t>(16);

				// [DOG-FREE] 头/载荷边界校验：event_data_size 是 15 位（最大
				// 32767 位），必须放得进 remaining 和包尾，否则 ReadArray 越界。
				const int header_bits = buffer.m_BitsRead - bits_read;
				if (header_bits <= 0 || header_bits > remaining
				    || static_cast<int>(event_data_size) > remaining - header_bits
				    || buffer.m_BitsRead + static_cast<int>(event_data_size) > static_cast<int>(buffer.m_MaxBit))
				{
					if (ShouldLogThrottled("pe-badsize"))
						LOGF(WARNING, "Dropped malformed PackedEvents entry (size {} header {} remaining {}) from {}", event_data_size, header_bits, remaining, player.GetName());
					drop_packed_events = true;
					break;
				}

				char event_data[4096 + 1];
				if (event_data_size)
				{
					buffer.ReadArray(event_data, event_data_size);
				}

				rage::datBitBuffer event_buffer(event_data, sizeof(event_data), true);
				event_buffer.m_MaxBit = event_data_size + 1;

				ReceiveNetGameEvent(player, event_id, event_index, event_handled_bits, event_buffer);

				remaining -= (int)buffer.m_BitsRead - bits_read;

				// [DOG-FREE] 防冻死：缓冲区读空后 datBitBuffer::Read 不再前进，
				// remaining 恒定会让网络线程永久循环（表现是整个游戏冻住）。
				if (buffer.m_BitsRead <= bits_read)
				{
					if (ShouldLogThrottled("pe-stuck"))
						LOGF(WARNING, "Dropped stuck PackedEvents (no progress) from {}", player.GetName());
					drop_packed_events = true;
					break;
				}
			}

			if (drop_packed_events)
				return; // 畸形包不再交给游戏处理

			break;
		}
		case rage::netMessage::Type::PackedReliables:
		{
			auto player = Players::GetByMessageId(fr_evt->m_MsgId);

			auto flags = buffer.Read<int>(4);

			if ((flags & 1) != 0)
			{
				auto timestamp = buffer.Read<std::uint32_t>(32);
				if (auto num_msgs = buffer.Read<int>(5))
					buffer.Seek(buffer.Read<std::uint32_t>(13));
			}

			if ((flags & 2) != 0)
			{
				if (auto num_msgs = buffer.Read<int>(5))
					buffer.Seek(buffer.Read<std::uint32_t>(13));
			}

			if ((flags & 4) != 0)
			{
				if (auto num_msgs = buffer.Read<int>(5))
				{
					auto sz = buffer.Read<std::uint32_t>(13);
					auto pos_now = buffer.m_BitsRead;
					while (pos_now + sz > buffer.m_BitsRead)
					{
						auto id = buffer.Read<std::uint16_t>(13);
						auto token = buffer.Read<int>(5);
						bool reject = false;

						if (Self::GetPed().GetPointer<void*>() && Self::GetPed().GetNetworkObjectId() == id)
						{
							if (player)
								LOGF(WARNING, "Blocked player deletion crash from {}", player.GetName());
							reject = true;
						}

						if (Self::GetVehicle() && Self::GetVehicle().HasControl() && Self::GetVehicle().GetNetworkObjectId() == id)
						{
							if (player)
								LOGF(WARNING, "Blocked vehicle deletion from {}", player.GetName());
							reject = true;
						}

						if (reject)
						{
							rage::datBitBuffer write_buf(fr_evt->m_Data, fr_evt->m_Length);
							write_buf.Seek(buffer.m_BitsRead - 5 - 13);
							write_buf.Write<std::uint16_t>(0xFFFF, 16);
						}
					}
				}
			}

			break;
		}
		case rage::netMessage::Type::KickPlayer:
		{
			if (!AnticheatBypass::IsFSLProvidingBattlEyeBypass())
				return;
			break;
		}
		case rage::netMessage::Type::BattlEyeCmd:
		{
			if (!AnticheatBypass::IsFSLProvidingBattlEyeBypass() && !AnticheatBypass::IsBattlEyeRunning())
			{
				char data[1028]{};
				int size = buffer.Read<int>(11);
				bool from_client = buffer.Read<bool>(1);
				buffer.Seek(4); // normalize before we read
				buffer.ReadArrayBytes(&data, size);

				if (from_client)
					break;

				Packet reply;
				char reply_buf[1028]{};
				int reply_sz = 0;

				auto op = data[0];

				if (op == 0)
				{
					char payload[] = {0x0, 0x5};
					reply_sz = sizeof(payload);
					memcpy(reply_buf, payload, reply_sz);
				}
				else if (op == 2 || op == 4)
				{
					char payload[] = {op, data[1]};
					reply_sz = sizeof(payload);
					memcpy(reply_buf, payload, reply_sz);
				}
				else if (op == 9)
				{
					reply_sz = size;
					memcpy(reply_buf, data, reply_sz);
				}

				reply.WriteMessageHeader(rage::netMessage::Type::BattlEyeCmd);
				reply.GetBuffer().Write<int>(reply_sz, 11);
				reply.GetBuffer().Write<bool>(true, 1);
				reply.GetBuffer().Seek(4);
				reply.GetBuffer().WriteArrayBytes(reply_buf, reply_sz);
				reply.Send(fr_evt->m_MsgId);
				return;
			}
			break;
		}
		default:
			break;
		}

		BaseHook::Get<Network::ReceiveNetMessage, DetourHook<decltype(&Network::ReceiveNetMessage)>>()->Original()(a1, mgr, event);
	}
}
