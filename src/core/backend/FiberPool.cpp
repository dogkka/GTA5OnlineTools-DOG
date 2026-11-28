#include "FiberPool.hpp"

#include "ScriptMgr.hpp"
#include "core/frontend/Notifications.hpp"

namespace YimMenu
{
	void FiberPool::InitImpl(int num_fibers)
	{
		for (std::size_t i = 0; i < num_fibers; ++i)
		{
			ScriptMgr::AddScript(std::make_unique<Script>(&ScriptEntry));
		}
	}

	void FiberPool::DestroyImpl()
	{
		std::lock_guard lock(m_Mutex);

		while (!m_Jobs.empty())
			m_Jobs.pop();
	}

	void FiberPool::PushImpl(std::function<void()> callback)
	{
		std::lock_guard lock(m_Mutex);
		m_Jobs.push(std::move(callback));
	}

	void FiberPool::Tick()
	{
		std::unique_lock lock(m_Mutex);

		if (!m_Jobs.empty())
		{
			auto job = std::move(m_Jobs.top());
			m_Jobs.pop();
			lock.unlock();

			// [DOG] 任务级异常隔离：单个功能抛出的 C++ 异常不再穿透到游戏回调层
			//（2026-10-13 保存载具路径异常直接击穿游戏导致闪退 —— 此为系统性防线）
			try
			{
				std::invoke(std::move(job));
			}
			catch (const std::exception& e)
			{
				LOG(WARNING) << "FiberPool job exception: " << e.what();
				Notifications::Show("菜单功能", std::format("功能执行出错（已拦截，不影响游戏）：{}", e.what()), NotificationType::Error);
			}
			catch (...)
			{
				LOG(WARNING) << "FiberPool job exception: unknown";
				Notifications::Show("菜单功能", "功能执行出错（已拦截，不影响游戏）。", NotificationType::Error);
			}
		}
	}

	void FiberPool::ScriptEntry()
	{
		while (g_Running)
		{
			FiberPool::GetInstance().Tick();
			ScriptMgr::Yield();
		}
	}
}
