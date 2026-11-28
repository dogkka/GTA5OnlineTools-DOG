#pragma once
#include "Crossmap.hpp"
#include "game/pointers/Pointers.hpp"
#include "types/script/scrNativeHandler.hpp"

#include <functional>

enum class NativeIndex;
namespace YimMenu
{
	class CustomCallContext : public rage::scrNativeCallContext
	{
		// [DOG] 返回值/参数栈的护栏哨兵（"DOGFREE"）。native 写坏栈时
		// 立刻丢弃这次调用的结果，而不是把垃圾继续喂给脚本。
		static constexpr std::uint64_t kCanary = 0x0045455246474F44ull;

	public:
		constexpr CustomCallContext()
		{
			ResetContext();
		}

		constexpr void ResetContext()
		{
			for (auto& value : m_ReturnStack)
				value = 0;
			m_ReturnValue = &m_ReturnStack[0];
			m_Args = &m_ArgStack[0];
			m_ArgCount = 0;
			m_NumVectorRefs = 0;
			m_ReturnCanary = kCanary;
			m_ArgCanary = kCanary;
		}

		constexpr bool ReturnValueInBounds() const
		{
			const void* begin = &m_ReturnStack[0];
			const void* end = &m_ReturnStack[10];
			return !std::less<const void*>{}(m_ReturnValue, begin) && std::less<const void*>{}(m_ReturnValue, end);
		}

		constexpr bool CanariesIntact() const
		{
			return m_ReturnCanary == kCanary && m_ArgCanary == kCanary;
		}

		// 参数上限保护：m_ArgStack 只有 40 格，越界会直接写穿后面的哨兵。
		template<typename T>
		constexpr void PushArg(T&& value)
		{
			if (m_ArgCount >= 40)
				return;
			rage::scrNativeCallContext::PushArg(std::forward<T>(value));
		}

	private:
		uint64_t m_ReturnStack[10];
		// 夹在两个栈之间：native 写超返回值栈时立刻被下一次 CanariesIntact 发现，
		// 而不是先把参数栈踩烂。
		std::uint64_t m_ReturnCanary = kCanary;
		uint64_t m_ArgStack[40];
		std::uint64_t m_ArgCanary = kCanary;
	};

	class NativeInvoker
	{
		static void DefaultHandler(rage::scrNativeCallContext* ctx);
		static inline std::array<rage::scrNativeHandler, g_Crossmap.size()> m_Handlers;
		static inline bool m_AreHandlersCached{false};

	public:
		constexpr NativeInvoker() {};

		constexpr void BeginCall()
		{
			m_CallContext.reset();
		}

		template<int index, bool fix_vectors>
		constexpr void EndCall()
		{
			m_Handlers[index](&m_CallContext);
			if (!m_CallContext.CanariesIntact() || !m_CallContext.ReturnValueInBounds())
			{
				m_CallContext.ResetContext();
				return;
			}
			if constexpr (fix_vectors)
				m_CallContext.FixVectors();
		}

		constexpr void EndCall(int index, bool fix_vectors)
		{
			m_Handlers[index](&m_CallContext);
			if (!m_CallContext.CanariesIntact() || !m_CallContext.ReturnValueInBounds())
			{
				m_CallContext.ResetContext();
				return;
			}
			if (fix_vectors)
				m_CallContext.FixVectors();
		}

		template<typename T>
		constexpr void PushArg(T&& value)
		{
			m_CallContext.PushArg(std::forward<T>(value));
		}

		template<typename T>
		constexpr T& GetReturnValue()
		{
			return *m_CallContext.GetReturnValue<T>();
		}

	public:
		static void CacheHandlers();

		template<int index, typename Ret, bool fix_vectors, typename... Args>
		static constexpr FORCEINLINE Ret Invoke(Args&&... args)
		{
			if (!m_AreHandlersCached) [[unlikely]] // we can't get rid of this unless we rewrite GetNativeHandler
				CacheHandlers();

			NativeInvoker invoker{};

			invoker.BeginCall();
			(invoker.PushArg(std::forward<Args>(args)), ...);
			invoker.EndCall<index, fix_vectors>();

			if constexpr (!std::is_same_v<Ret, void>)
			{
				return invoker.GetReturnValue<Ret>();
			}
		}

		static inline rage::scrNativeHandler GetNativeHandler(NativeIndex index)
		{
			if (!m_AreHandlersCached) [[unlikely]]
				CacheHandlers();

			return m_Handlers[(int)index];
		}

		static inline bool AreHandlersCached()
		{
			return m_AreHandlersCached;
		}

		CustomCallContext m_CallContext{};
	};
}
