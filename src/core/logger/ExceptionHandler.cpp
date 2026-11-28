#include "ExceptionHandler.hpp"

#include "StackTrace.hpp"
#include "core/logger/Breadcrumbs.hpp"

#include <dbghelp.h>
#include <hde64.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>

namespace YimMenu
{
	namespace
	{
		std::filesystem::path g_CrashDumpFolder;
		std::atomic<int> g_DumpCount{0};

		// [DOG 2026-11-28] 未处理异常处理器重入保护。执行类/坏指针异常如果在
		// 处理器里被强行“恢复”，会在同一线程反复命中，曾把进程拖死。
		// 进入处理器后任何再次命中直接放行给系统。
		std::atomic<DWORD> g_HandlingThread{0};

		// [DOG 2026-11-28] 异常风暴断路：5 秒内超过阈值说明恢复逻辑已经在
		// 坏数据上循环。落一份现场后终止进程，避免继续踩烂游戏状态。
		std::atomic<DWORD> g_ExcWindowStart{0};
		std::atomic<int> g_ExcWindowCount{0};
		std::atomic<bool> g_ExcStormTripped{false};

		// [DOG 2026-11-28] 手工映射下游戏线程没有本模块的 DLL_THREAD_ATTACH，
		// thread_local 的非平凡对象是未构造状态 —— 处理器自己就会崩。
		// 改成进程级 POD 记录 + 互斥。
		constexpr std::size_t kMaxLogged = 64;
		std::size_t g_LoggedHashes[kMaxLogged]{};
		std::size_t g_LoggedCount = 0;
		std::mutex g_TraceMutex;

		constexpr char kHexDigits[] = "0123456789ABCDEF";

		std::filesystem::path CrashFilePath(const wchar_t* file_name)
		{
			if (g_CrashDumpFolder.empty())
				return {};
			return g_CrashDumpFolder / file_name;
		}

		// 纯 Win32 追加一行，不碰 CRT/容器/锁：任何线程都能安全走完。
		void AppendRawLine(const std::filesystem::path& path, const char* line, std::size_t len, std::size_t rotate_at)
		{
			if (path.empty() || line == nullptr || len == 0)
				return;

			HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA,
			    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (file == INVALID_HANDLE_VALUE)
				return;

			LARGE_INTEGER size{};
			if (GetFileSizeEx(file, &size) && static_cast<std::size_t>(size.QuadPart) > rotate_at)
			{
				CloseHandle(file);
				auto backup = path;
				backup += L".1";
				MoveFileExW(path.c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING);
				return;
			}

			DWORD written = 0;
			WriteFile(file, line, static_cast<DWORD>(len), &written, nullptr);
			CloseHandle(file);
		}
	}

	void ExceptionHandler::SetCrashDumpFolder(const std::filesystem::path& folder)
	{
		g_CrashDumpFolder = folder;
		PruneCrashDumps();
	}

	// [DOG] 崩溃转储按进程限 8 个，但跨会话会一直堆（每个约 2.5MB）。
	// 启动时只保留最新 10 个。
	void ExceptionHandler::PruneCrashDumps()
	{
		if (g_CrashDumpFolder.empty())
			return;

		std::error_code ec;
		if (!std::filesystem::is_directory(g_CrashDumpFolder, ec))
			return;

		struct Item
		{
			std::filesystem::path path;
			std::filesystem::file_time_type time;
		};

		std::vector<Item> dumps;
		for (auto it = std::filesystem::directory_iterator(g_CrashDumpFolder, ec);
		     !ec && it != std::filesystem::directory_iterator(); it.increment(ec))
		{
			if (!it->is_regular_file(ec) || it->path().extension() != L".dmp")
				continue;
			dumps.push_back({it->path(), it->last_write_time(ec)});
		}

		constexpr std::size_t kKeep = 10;
		if (dumps.size() <= kKeep)
			return;

		std::sort(dumps.begin(), dumps.end(), [](const Item& a, const Item& b) {
			return a.time > b.time;
		});

		for (std::size_t i = kKeep; i < dumps.size(); ++i)
			std::filesystem::remove(dumps[i].path, ec);
	}

	// [DOG] 致命异常落盘 minidump（配合 cout.log 中的符号化栈 + 面包屑定位崩溃点）
	static void WriteCrashDump(EXCEPTION_POINTERS* exception_info)
	{
		if (g_CrashDumpFolder.empty() || g_DumpCount.fetch_add(1) >= 8)
			return;

		std::error_code ec;
		std::filesystem::create_directories(g_CrashDumpFolder, ec);

		SYSTEMTIME local_time{};
		GetLocalTime(&local_time);
		wchar_t name[128];
		swprintf_s(name, L"crash_%04u%02u%02u_%02u%02u%02u_%u.dmp",
		    local_time.wYear, local_time.wMonth, local_time.wDay,
		    local_time.wHour, local_time.wMinute, local_time.wSecond, GetCurrentProcessId());

		auto path = g_CrashDumpFolder / name;
		auto file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return;

		MINIDUMP_EXCEPTION_INFORMATION info{};
		info.ThreadId          = GetCurrentThreadId();
		info.ExceptionPointers = exception_info;
		info.ClientPointers    = FALSE;

		MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file,
		    static_cast<MINIDUMP_TYPE>(MiniDumpNormal | MiniDumpWithThreadInfo), &info, nullptr, nullptr);
		CloseHandle(file);
		LOG(FATAL) << "Crash dump written: " << path.string();
	}

	// [DOG] 纯 Win32 的异常行：不依赖 CRT、容器、锁，任何线程都能走完。
	static void RawExcLine(const EXCEPTION_RECORD* record)
	{
		auto path = CrashFilePath(L"do_exc.txt");
		if (path.empty())
			return;

		char line[320]{};
		int p = std::snprintf(line, sizeof(line),
		    "t=%llu code=0x%08X ip=0x%llX tid=%lu flags=0x%08X n=%lu p0=0x%llX p1=0x%llX\r\n",
		    static_cast<unsigned long long>(GetTickCount64()),
		    static_cast<unsigned>(record->ExceptionCode),
		    static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(record->ExceptionAddress)),
		    GetCurrentThreadId(),
		    static_cast<unsigned>(record->ExceptionFlags),
		    static_cast<unsigned long>(record->NumberParameters),
		    record->NumberParameters > 0 ? static_cast<unsigned long long>(record->ExceptionInformation[0]) : 0ull,
		    record->NumberParameters > 1 ? static_cast<unsigned long long>(record->ExceptionInformation[1]) : 0ull);
		if (p <= 0)
			return;

		AppendRawLine(path, line, static_cast<std::size_t>(p), 8 * 1024 * 1024);
	}

	// [DOG] 崩溃现场采集：minidump 只含栈上引用过的页，函数体大多缺失
	// （实测 fault 前 0x180 全读不出有效指令）。这里把 fault±0x180 与栈顶
	// 0x400 的原始字节直接落盘，供离线反汇编还原崩溃函数。
	static void CaptureCrashSite(const EXCEPTION_POINTERS* exception_info)
	{
		auto path = CrashFilePath(L"crashsite.log");
		if (path.empty())
			return;

		HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA,
		    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return;

		LARGE_INTEGER size{};
		if (GetFileSizeEx(file, &size) && size.QuadPart > 4 * 1024 * 1024)
		{
			CloseHandle(file);
			auto backup = path;
			backup += L".1";
			MoveFileExW(path.c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING);
			return;
		}

		char line[1024]{};

		auto writeLine = [&](const char* text) {
			DWORD written = 0;
			WriteFile(file, text, static_cast<DWORD>(std::strlen(text)), &written, nullptr);
			WriteFile(file, "\r\n", 2, &written, nullptr);
		};

		auto putHex = [](char* out, unsigned long long value, int digits) {
			for (int i = 0; i < digits; ++i)
				out[digits - 1 - i] = kHexDigits[(value >> (i * 4)) & 0xF];
			return digits;
		};

		const auto fault = reinterpret_cast<std::uintptr_t>(exception_info->ExceptionRecord->ExceptionAddress);

		std::uintptr_t game_base = 0;
		std::uintptr_t game_end = 0;
		if (HMODULE game = GetModuleHandleA("GTA5_Enhanced.exe"))
		{
			game_base = reinterpret_cast<std::uintptr_t>(game);
			game_end = game_base;
			auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(game);
			if (dos->e_magic == IMAGE_DOS_SIGNATURE)
			{
				auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<std::uint8_t*>(game) + dos->e_lfanew);
				if (nt->Signature == IMAGE_NT_SIGNATURE)
					game_end = game_base + nt->OptionalHeader.SizeOfImage;
			}
		}

		// 手工映射时 GetModuleHandle 拿不到自己，用 VirtualQuery 反推分配基址。
		std::uintptr_t self_base = 0;
		{
			MEMORY_BASIC_INFORMATION mbi{};
			if (VirtualQuery(reinterpret_cast<LPCVOID>(&CaptureCrashSite), &mbi, sizeof(mbi)))
				self_base = reinterpret_cast<std::uintptr_t>(mbi.AllocationBase);
		}

		auto writeTag = [&](const char* label, std::uintptr_t address) {
			int p = 0;
			auto put = [&](const char* text) {
				while (*text && p < static_cast<int>(sizeof(line)) - 2)
					line[p++] = *text++;
			};
			put(label);
			put(" 0x");
			p += putHex(line + p, address, 16);

			MEMORY_BASIC_INFORMATION mbi{};
			const bool have_region = VirtualQuery(reinterpret_cast<LPCVOID>(address), &mbi, sizeof(mbi)) != 0;
			const auto region_base = have_region ? reinterpret_cast<std::uintptr_t>(mbi.AllocationBase) : 0;

			if (game_base && address >= game_base && address < game_end)
			{
				put(" GTA5+0x");
				p += putHex(line + p, address - game_base, 8);
			}
			else if (self_base && region_base == self_base)
			{
				put(" self+0x");
				p += putHex(line + p, address - self_base, 8);
			}
			else if (have_region)
			{
				put(" mod+0x");
				p += putHex(line + p, address - region_base, 8);
				put(" base=0x");
				p += putHex(line + p, region_base, 12);
			}
			line[p] = '\0';
			writeLine(line);
		};

		auto hexWindow = [&](std::uintptr_t base, int count, const char* tag) {
			writeLine(tag);
			for (int off = 0; off < count; off += 16)
			{
				unsigned char buf[16]{};
				SIZE_T got = 0;
				if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(base + off), buf, 16, &got) || got == 0)
					break;

				int p = putHex(line, static_cast<unsigned long long>(off), 4);
				line[p++] = ':';
				for (SIZE_T i = 0; i < got; ++i)
				{
					line[p++] = ' ';
					line[p++] = kHexDigits[buf[i] >> 4];
					line[p++] = kHexDigits[buf[i] & 0xF];
				}
				line[p] = '\0';
				writeLine(line);
			}
		};

		{
			int p = 0;
			p += putHex(line + p, static_cast<unsigned long long>(GetTickCount64()), 10);
			line[p++] = ' ';
			line[p++] = 'f';
			line[p++] = '=';
			p += putHex(line + p, fault, 16);
			line[p++] = ' ';
			line[p++] = 'c';
			line[p++] = '=';
			p += putHex(line + p, exception_info->ExceptionRecord->ExceptionCode, 8);
			line[p++] = ' ';
			line[p++] = 's';
			line[p++] = 'p';
			line[p++] = '=';
			p += putHex(line + p, exception_info->ContextRecord->Rsp, 16);
			line[p++] = ' ';
			line[p++] = 'b';
			line[p++] = 'p';
			line[p++] = '=';
			p += putHex(line + p, exception_info->ContextRecord->Rbp, 16);
			line[p] = '\0';
			writeLine("--- crashsite ---");
			writeLine(line);
		}

		writeTag("fault", fault);
		hexWindow(fault - 0x180, 0x480, "code:");
		hexWindow(exception_info->ContextRecord->Rsp - 0x40, 0x400, "stack:");

		// 栈上的返回地址 → 代码窗口，用于离线还原整条调用链。
		{
			unsigned char stack_buf[0x400]{};
			SIZE_T got = 0;
			if (ReadProcessMemory(GetCurrentProcess(),
			        reinterpret_cast<const void*>(exception_info->ContextRecord->Rsp - 0x40),
			        stack_buf, sizeof(stack_buf), &got)
			    && got >= 8)
			{
				std::uintptr_t seen[16]{};
				int dumped = 0;
				for (SIZE_T i = 0; i + 8 <= got && dumped < 12; i += 8)
				{
					std::uintptr_t value = 0;
					std::memcpy(&value, stack_buf + i, 8);

					const bool in_game = game_base && value >= game_base && value < game_end;
					bool in_self = false;
					if (self_base)
					{
						MEMORY_BASIC_INFORMATION mbi{};
						in_self = VirtualQuery(reinterpret_cast<LPCVOID>(value), &mbi, sizeof(mbi))
						    && reinterpret_cast<std::uintptr_t>(mbi.AllocationBase) == self_base;
					}
					if (!in_game && !in_self)
						continue;

					bool duplicate = false;
					for (int k = 0; k < dumped; ++k)
					{
						if (seen[k] == value)
						{
							duplicate = true;
							break;
						}
					}
					if (duplicate)
						continue;

					seen[dumped++] = value;
					writeTag("ret", value);
					hexWindow(value - 0x40, 0xC0, "ret-code:");
				}
			}
		}

		CloseHandle(file);
	}

	inline auto HashStackTrace(std::vector<uint64_t> stack_trace)
	{
		auto data = reinterpret_cast<const char*>(stack_trace.data());
		std::size_t size = stack_trace.size() * sizeof(uint64_t);

		return std::hash<std::string_view>()({data, size});
	}

	// [DOG] 首次机会（first-chance）捕获。游戏/BattlEye 有自己的异常机制，
	// 等走到未处理过滤器时现场可能已经被吃掉（实测会话拆除时的 AV 在这里
	// 一条记录都没有）。VEH 更早，先记录+落盘，再原样放行，绝不吞异常。

	// IsBadReadPtr 一类探测 API 靠故意触发 AV 工作，属于正常路径，不能当崩溃。
	static bool IsProbeApiFault(const EXCEPTION_POINTERS* exception_info)
	{
		if (exception_info->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
			return false;

		const auto rip = reinterpret_cast<std::uintptr_t>(exception_info->ExceptionRecord->ExceptionAddress);
		const struct
		{
			const void* fn;
			std::uintptr_t span;
		} probes[] = {
		    {reinterpret_cast<const void*>(&IsBadReadPtr), 0x100},
		    {reinterpret_cast<const void*>(&IsBadWritePtr), 0x100},
		    {reinterpret_cast<const void*>(&IsBadStringPtrA), 0x100},
		    {reinterpret_cast<const void*>(&IsBadStringPtrW), 0x100},
		};

		for (const auto& probe : probes)
		{
			const auto start = reinterpret_cast<std::uintptr_t>(probe.fn);
			if (rip >= start && rip < start + probe.span)
				return true;
		}

		return false;
	}

	static LONG CALLBACK FirstChanceCapture(EXCEPTION_POINTERS* exception_info)
	{
		if (IsProbeApiFault(exception_info))
			return EXCEPTION_CONTINUE_SEARCH;

		const DWORD code = exception_info->ExceptionRecord->ExceptionCode;
		const bool worth_capture = code == EXCEPTION_ACCESS_VIOLATION
		    || code == EXCEPTION_ILLEGAL_INSTRUCTION
		    || code == EXCEPTION_STACK_OVERFLOW
		    || code == EXCEPTION_IN_PAGE_ERROR
		    || code == 0xC0000374 /* STATUS_HEAP_CORRUPTION */
		    || code == 0xC0000409 /* STATUS_STACK_BUFFER_OVERRUN / fastfail */;
		if (!worth_capture)
			return EXCEPTION_CONTINUE_SEARCH;

		// MiniDumpWriteDump 要几百毫秒；故障风暴时每次都写会把游戏卡成幻灯片。
		static volatile LONG capture_count = 0;
		static volatile LONG last_capture_tick = 0;
		const LONG seq = InterlockedIncrement(&capture_count);
		const LONG now = static_cast<LONG>(GetTickCount());
		if (seq <= 4 && (now - last_capture_tick) >= 2000)
		{
			last_capture_tick = now;
			RawExcLine(exception_info->ExceptionRecord);
			CaptureCrashSite(exception_info);
			WriteCrashDump(exception_info);
			Logger::FlushQueue();
		}

		return EXCEPTION_CONTINUE_SEARCH;
	}

	ExceptionHandler::ExceptionHandler()
	{
		LOG(INFO) << "ExceptionHandler initialized";
		m_OldErrorMode = SetErrorMode(0);
		m_Handler = reinterpret_cast<void*>(SetUnhandledExceptionFilter(&VectoredExceptionHandler));
		m_FirstChance = AddVectoredExceptionHandler(1, &FirstChanceCapture);
	}

	ExceptionHandler::~ExceptionHandler()
	{
		SetErrorMode(m_OldErrorMode);
		if (m_FirstChance)
			RemoveVectoredExceptionHandler(m_FirstChance);
		SetUnhandledExceptionFilter(reinterpret_cast<decltype(&VectoredExceptionHandler)>(m_Handler));
	}

	// [DOG] 进程级静态 + 互斥：手工映射下任意线程都能安全使用。
	static StackTrace trace;
	LONG VectoredExceptionHandler(EXCEPTION_POINTERS* exception_info)
	{
		const DWORD current_thread = GetCurrentThreadId();
		DWORD expected = 0;
		if (!g_HandlingThread.compare_exchange_strong(expected, current_thread))
			return EXCEPTION_CONTINUE_SEARCH; // 重入：不再改上下文、不再写日志

		struct HandlingGuard
		{
			~HandlingGuard() { g_HandlingThread.store(0); }
		} handling_guard;

		const auto exception_code = exception_info->ExceptionRecord->ExceptionCode;
		if (exception_code == EXCEPTION_BREAKPOINT || exception_code == DBG_PRINTEXCEPTION_C || exception_code == DBG_PRINTEXCEPTION_WIDE_C)
			return EXCEPTION_CONTINUE_SEARCH;

		// [DOG] 异常风暴断路：5 秒窗口内超过 256 条未处理异常，
		// 说明恢复逻辑已经在坏数据上循环。落现场后终止，避免继续踩烂状态。
		{
			const DWORD now = GetTickCount();
			const DWORD window_start = g_ExcWindowStart.load(std::memory_order_relaxed);
			if (window_start == 0 || now - window_start > 5000)
			{
				g_ExcWindowStart.store(now, std::memory_order_relaxed);
				g_ExcWindowCount.store(0, std::memory_order_relaxed);
			}
			if (g_ExcWindowCount.fetch_add(1, std::memory_order_relaxed) + 1 > 256)
			{
				if (!g_ExcStormTripped.exchange(true))
				{
					LOG(FATAL) << "Exception storm: >256 unhandled exceptions in 5s; terminating to avoid state corruption";
					RawExcLine(exception_info->ExceptionRecord);
					CaptureCrashSite(exception_info);
					WriteCrashDump(exception_info);
					Logger::FlushQueue();
				}
				TerminateProcess(GetCurrentProcess(), static_cast<UINT>(exception_code));
			}
		}

		// 先落一行纯 Win32 记录：后面任何一步崩了，至少知道 fault 在哪里。
		RawExcLine(exception_info->ExceptionRecord);

		// [DOG] C++ 异常（0xE06D7363）与不可继续异常：直接放行给运行时/系统处理。
		// 过去被后面的“指令解码 + 强制恢复”逻辑误处理 → NONCONTINUABLE 循环 + 处理器内
		// dbghelp 符号解析栈溢出，把游戏二次击杀（2026-10-13 保存载具崩溃实锤）。
		if (exception_code == 0xE06D7363 || (exception_info->ExceptionRecord->ExceptionFlags & EXCEPTION_NONCONTINUABLE))
		{
			LOG(FATAL) << "Non-resumable exception (C++/noncontinuable) reached top level; passing through";
			Breadcrumbs::DumpToLog();
			CaptureCrashSite(exception_info);
			WriteCrashDump(exception_info);
			Logger::FlushQueue();
			return EXCEPTION_CONTINUE_SEARCH;
		}

		// [DOG] 执行类异常（NX、跳飞）绝不能被“强制返回”恢复：返回地址本身
		// 不可信，强行改 RIP 只会制造下一次异常。记录后交给系统处理。
		if (exception_code == EXCEPTION_ACCESS_VIOLATION
		    && exception_info->ExceptionRecord->NumberParameters >= 1
		    && exception_info->ExceptionRecord->ExceptionInformation[0] == EXCEPTION_EXECUTE_FAULT)
		{
			{
				std::lock_guard lock(g_TraceMutex);
				trace.NewStackTrace(exception_info);
				LOG(FATAL) << trace;
			}
			LOGF(FATAL, "Execute fault at {:#x}; refusing forced recovery",
			    reinterpret_cast<uintptr_t>(exception_info->ExceptionRecord->ExceptionAddress));
			Breadcrumbs::DumpToLog();
			CaptureCrashSite(exception_info);
			WriteCrashDump(exception_info);
			Logger::FlushQueue();
			return EXCEPTION_CONTINUE_SEARCH;
		}

		{
			std::lock_guard lock(g_TraceMutex);
			trace.NewStackTrace(exception_info);
			const auto trace_hash = HashStackTrace(trace.GetFramePointers());

			bool seen = false;
			for (std::size_t i = 0; i < g_LoggedCount; ++i)
			{
				if (g_LoggedHashes[i] == trace_hash)
				{
					seen = true;
					break;
				}
			}

			if (!seen)
			{
				LOG(FATAL) << trace;
				Breadcrumbs::DumpToLog();
				Logger::FlushQueue();

				if (g_LoggedCount < kMaxLogged)
					g_LoggedHashes[g_LoggedCount++] = trace_hash;
			}
		}

		if (exception_info->ExceptionRecord->NumberParameters >= 1
		    && exception_info->ExceptionRecord->ExceptionInformation[0] == EXCEPTION_EXECUTE_FAULT)
		{
			auto return_address_ptr = (uint64_t*)exception_info->ContextRecord->Rsp;
			if (IsBadReadPtr(reinterpret_cast<void*>(return_address_ptr), 8))
			{
				LOG(FATAL) << "Cannot resume execution, crashing (failed to find valid return address)";
				CaptureCrashSite(exception_info);
				WriteCrashDump(exception_info);
				Logger::FlushQueue();
				return EXCEPTION_CONTINUE_SEARCH;
			}
			else
			{
				LOG(FATAL) << "Force returning from function";
				exception_info->ContextRecord->Rip = *return_address_ptr;
				exception_info->ContextRecord->Rsp += 8;
			}
		}
		else
		{
			hde64s opcode{};
			hde64_disasm(reinterpret_cast<void*>(exception_info->ContextRecord->Rip), &opcode);
			if (opcode.flags & F_ERROR)
			{
				LOG(FATAL) << "Cannot resume execution, crashing (failed to decode insn)";
				CaptureCrashSite(exception_info);
				WriteCrashDump(exception_info);
				Logger::FlushQueue();
				return EXCEPTION_CONTINUE_SEARCH;
			}

			if (opcode.opcode == 0xFF && opcode.modrm_reg == 4) // JMP (FF /4)
			{
				auto return_address_ptr = (uint64_t*)exception_info->ContextRecord->Rsp;
				if (IsBadReadPtr(reinterpret_cast<void*>(return_address_ptr), 8))
				{
					LOG(FATAL) << "Cannot resume execution, crashing";
					CaptureCrashSite(exception_info);
					WriteCrashDump(exception_info);
					Logger::FlushQueue();
					return EXCEPTION_CONTINUE_SEARCH;
				}
				else
				{
					exception_info->ContextRecord->Rip = *return_address_ptr;
					exception_info->ContextRecord->Rsp += 8;
				}
			}
			else
			{
				if (opcode.opcode == 0x8B && opcode.modrm_mod != 3)
				{
					uint8_t regId = opcode.modrm_reg | (opcode.rex_r << 3);
					if (regId == 4)
						return EXCEPTION_CONTINUE_SEARCH;

					exception_info->ContextRecord->Rip += opcode.len;
					switch (regId)
					{
					case 0: exception_info->ContextRecord->Rax = 0; break;
					case 1: exception_info->ContextRecord->Rcx = 0; break;
					case 2: exception_info->ContextRecord->Rdx = 0; break;
					case 3: exception_info->ContextRecord->Rbx = 0; break;
					case 5: exception_info->ContextRecord->Rbp = 0; break;
					case 6: exception_info->ContextRecord->Rsi = 0; break;
					case 7: exception_info->ContextRecord->Rdi = 0; break;
					case 8: exception_info->ContextRecord->R8 = 0; break;
					case 9: exception_info->ContextRecord->R9 = 0; break;
					case 10: exception_info->ContextRecord->R10 = 0; break;
					case 11: exception_info->ContextRecord->R11 = 0; break;
					case 12: exception_info->ContextRecord->R12 = 0; break;
					case 13: exception_info->ContextRecord->R13 = 0; break;
					case 14: exception_info->ContextRecord->R14 = 0; break;
					case 15: exception_info->ContextRecord->R15 = 0; break;
					}
				}
				else
				{
					exception_info->ContextRecord->Rip += opcode.len;
				}
			}
		}

		return EXCEPTION_CONTINUE_EXECUTION;
	}
}

static YimMenu::ExceptionHandler _ExceptionHandler{};
