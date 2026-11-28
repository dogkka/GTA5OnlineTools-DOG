#pragma once
// [DOG] 结算 / 领取类一次性操作的防连点（3 秒窗口，与赌场转盘同款）：
// 短时间内连续结算会挤爆 R* 交易通道 → 弹「交易失败：收到过多请求」，钱可能不到账。
#include <chrono>
#include <cstdint>

#include "core/frontend/Notifications.hpp"

namespace YimMenu::Features
{
	class RecoveryClickGuard
	{
	public:
		// 返回 false = 本次点击被忽略（窗口内重复点击）
		bool Pass(std::chrono::milliseconds window = std::chrono::milliseconds(3000))
		{
			const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
			if (m_LastMs != 0 && now - m_LastMs < window.count())
				return false;
			m_LastMs = now;
			return true;
		}

		// 被忽略时统一提示（UI 标注：连续结算 = 交易限流风险）
		static void WarnTooFast(const char* title)
		{
			Notifications::Show(title, "点击过快：结算类操作请间隔片刻再试。短时间内连续结算会触发交易限流（「交易失败：请求过多」），钱可能不到账。", NotificationType::Warning);
		}

	private:
		std::int64_t m_LastMs = 0;
	};
}
