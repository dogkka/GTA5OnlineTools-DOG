#include "BoolCommand.hpp"
#include "core/backend/FiberPool.hpp"
#include "Commands.hpp"
#include "core/logger/Breadcrumbs.hpp"

#include <cstdio>

namespace YimMenu
{
	BoolCommand::BoolCommand(std::string name, std::string label, std::string description, bool def_value) :
	    Command(name, label, description, 0),
	    m_State(def_value)
	{
		Commands::AddBoolCommand(this);
	}

	void BoolCommand::OnCall()
	{
		SetState(!m_State);
	}

	void BoolCommand::SaveState(nlohmann::json& value)
	{
		value = m_State;
	}

	void BoolCommand::LoadState(nlohmann::json& value)
	{
		m_State = value;
	}

	bool BoolCommand::GetState()
	{
		return m_State;
	}

	void BoolCommand::SetState(bool state)
	{
		if (state != m_State)
		{
			char detail[Breadcrumbs::kDetailSize];
			std::snprintf(detail, sizeof(detail), "%s -> %s", m_Name.c_str(), state ? "ON" : "OFF");
			Breadcrumbs::Record("toggle", detail);
		}

		if (state && !m_State)
		{
			FiberPool::Push([this] {
				OnEnable();
				m_Ready = true;
			});
		}
		else if (!state && m_State)
		{
			FiberPool::Push([this] {
				OnDisable();
				m_Ready = true;
			});
		}

		m_Ready = false;
		m_State = state;
		MarkDirty();
	}

	void BoolCommand::Initialize()
	{
		OnEnable();
		m_Ready = true;
	}

	void BoolCommand::Shutdown()
	{
		m_Ready = false;
		OnDisable();
	}
}
