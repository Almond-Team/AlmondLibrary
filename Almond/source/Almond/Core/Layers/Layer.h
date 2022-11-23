#pragma once

#include "Almond/Core/Base.h"
#include "Almond/Core/Timestep.h"
#include "Almond/Events/Event.h"

namespace Almond {

	class Layer
	{
	public:
		explicit Layer(std::string debugName = "Layer");
		virtual ~Layer() = default;

		virtual void OnAttach() {}
		virtual void OnDetach() {}
		virtual void OnUpdate(Timestep ts) {}
		virtual void OnImGuiRender() {}
		virtual void OnEvent(Event& event) {}

		const std::string& GetName() const { return m_DebugName; }
	protected:
		std::string m_DebugName;
	};

}

