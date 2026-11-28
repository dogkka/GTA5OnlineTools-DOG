#include "core/commands/BoolCommand.hpp"
#include "game/backend/NativeHooks.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
	static void NetworkCasinoCanBetHook(rage::scrNativeCallContext* ctx);
	static void NetworkCasinoCanBuyChipsPVCHook(rage::scrNativeCallContext* ctx);
	// [DOG] 2.1.42：完整覆盖"能不能下注"判定族（地区限制分散在多个 native 上——
	// 只放 CAN_BET / CAN_BUY_CHIPS_PVC 时，槽机仍会弹「此功能不可用」）
	static void NetworkMoneyCanBetHook(rage::scrNativeCallContext* ctx);
	static void NetworkCanBetHook(rage::scrNativeCallContext* ctx);
	static void NetworkCasinoCanBetPVCHook(rage::scrNativeCallContext* ctx);
	static void NetworkCasinoCanBetAmountHook(rage::scrNativeCallContext* ctx);

	class BypassCasinoRestrictions : public BoolCommand
	{
		using BoolCommand::BoolCommand;

		virtual void OnEnable() override
		{
			static auto hooked = []() {
				NativeHooks::AddHook(NativeHooks::ALL_SCRIPTS, NativeIndex::NETWORK_MONEY_CAN_BET, &NetworkMoneyCanBetHook);
				NativeHooks::AddHook(NativeHooks::ALL_SCRIPTS, NativeIndex::NETWORK_CAN_BET, &NetworkCanBetHook);
				NativeHooks::AddHook(NativeHooks::ALL_SCRIPTS, NativeIndex::NETWORK_CASINO_CAN_BET, &NetworkCasinoCanBetHook);
				NativeHooks::AddHook(NativeHooks::ALL_SCRIPTS, NativeIndex::NETWORK_CASINO_CAN_BET_PVC, &NetworkCasinoCanBetPVCHook);
				NativeHooks::AddHook(NativeHooks::ALL_SCRIPTS, NativeIndex::NETWORK_CASINO_CAN_BET_AMOUNT, &NetworkCasinoCanBetAmountHook);
				NativeHooks::AddHook(NativeHooks::ALL_SCRIPTS, NativeIndex::NETWORK_CASINO_CAN_BUY_CHIPS_PVC, &NetworkCasinoCanBuyChipsPVCHook);
				return true;
			}();
		}
	};

	static BypassCasinoRestrictions _BypassCasinoRestrictions{"bypasscasinogeoblock", "绕过赌场地区限制", "绕过所有赌场地区限制"}; // TODO: enable by default?

	static void NetworkCasinoCanBetHook(rage::scrNativeCallContext* ctx)
	{
		if (_BypassCasinoRestrictions.GetState())
			return ctx->SetReturnValue(TRUE);
		NativeInvoker::GetNativeHandler(NativeIndex::NETWORK_CASINO_CAN_BET)(ctx);
	}

	static void NetworkCasinoCanBuyChipsPVCHook(rage::scrNativeCallContext* ctx)
	{
		if (_BypassCasinoRestrictions.GetState())
			return ctx->SetReturnValue(TRUE);
		NativeInvoker::GetNativeHandler(NativeIndex::NETWORK_CASINO_CAN_BUY_CHIPS_PVC)(ctx);
	}

	static void NetworkMoneyCanBetHook(rage::scrNativeCallContext* ctx)
	{
		if (_BypassCasinoRestrictions.GetState())
			return ctx->SetReturnValue(TRUE);
		NativeInvoker::GetNativeHandler(NativeIndex::NETWORK_MONEY_CAN_BET)(ctx);
	}

	static void NetworkCanBetHook(rage::scrNativeCallContext* ctx)
	{
		if (_BypassCasinoRestrictions.GetState())
			return ctx->SetReturnValue(TRUE);
		NativeInvoker::GetNativeHandler(NativeIndex::NETWORK_CAN_BET)(ctx);
	}

	static void NetworkCasinoCanBetPVCHook(rage::scrNativeCallContext* ctx)
	{
		if (_BypassCasinoRestrictions.GetState())
			return ctx->SetReturnValue(TRUE);
		NativeInvoker::GetNativeHandler(NativeIndex::NETWORK_CASINO_CAN_BET_PVC)(ctx);
	}

	static void NetworkCasinoCanBetAmountHook(rage::scrNativeCallContext* ctx)
	{
		if (_BypassCasinoRestrictions.GetState())
			return ctx->SetReturnValue(TRUE);
		NativeInvoker::GetNativeHandler(NativeIndex::NETWORK_CASINO_CAN_BET_AMOUNT)(ctx);
	}
}
