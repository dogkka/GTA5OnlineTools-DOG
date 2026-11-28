#include "core/logger/Breadcrumbs.hpp"

#include <cstdio>
#include <cstring>
#include <ctime>

namespace YimMenu
{
	namespace
	{
		std::array<Breadcrumbs::Entry, Breadcrumbs::kCapacity> g_Entries{};
		std::atomic<std::uint32_t> g_NextIndex{0};

		SRWLOCK& GetLock()
		{
			static SRWLOCK lock = SRWLOCK_INIT;
			return lock;
		}
	}

	void Breadcrumbs::Record(const char* tag, const char* detail)
	{
		if (!tag)
			tag = "?";
		if (!detail)
			detail = "";

		auto& lock = GetLock();
		AcquireSRWLockExclusive(&lock);

		auto& entry = g_Entries[g_NextIndex.load(std::memory_order_relaxed) % kCapacity];
		entry.timeMs = std::chrono::duration_cast<std::chrono::milliseconds>(
		                   std::chrono::system_clock::now().time_since_epoch())
		                   .count();
		std::snprintf(entry.tag, kTagSize, "%s", tag);
		std::snprintf(entry.detail, kDetailSize, "%s", detail);
		g_NextIndex.fetch_add(1, std::memory_order_relaxed);

		ReleaseSRWLockExclusive(&lock);
	}

	void Breadcrumbs::DumpToLog()
	{
		Entry snapshot[kCapacity];
		std::uint32_t next = 0;

		{
			auto& lock = GetLock();
			AcquireSRWLockExclusive(&lock);
			next = g_NextIndex.load(std::memory_order_relaxed);
			std::memcpy(snapshot, g_Entries.data(), sizeof(snapshot));
			ReleaseSRWLockExclusive(&lock);
		}

		const auto count = next < kCapacity ? next : kCapacity;
		const auto start = next - count; // 最旧一条的序号

		char header[96];
		std::snprintf(header, sizeof(header), "===== Breadcrumbs (recent %zu actions) =====", static_cast<std::size_t>(count));
		LOG(FATAL) << header;
		for (std::uint32_t i = 0; i < count; ++i)
		{
			const auto& entry = snapshot[(start + i) % kCapacity];

			const std::time_t seconds = static_cast<std::time_t>(entry.timeMs / 1000);
			std::tm local{};
			localtime_s(&local, &seconds);

			char line[kTagSize + kDetailSize + 48];
			std::snprintf(line, sizeof(line), "[%02d:%02d:%02d] %s | %s",
			    local.tm_hour, local.tm_min, local.tm_sec, entry.tag, entry.detail);
			LOG(FATAL) << line;
		}
		LOG(FATAL) << "===== Breadcrumbs end =====";
	}
}
