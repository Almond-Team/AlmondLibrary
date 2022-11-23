#pragma once

#include "Almond/Core/Layers/Layer.h"

#include "Almond/Events/ApplicationEvent.h"

namespace Almond {

	class ImGuiLayer : public Layer
	{
	public:
		ImGuiLayer();
		~ImGuiLayer() = default;

		virtual void OnAttach() override;
		virtual void OnDetach() override;
		virtual void OnEvent(Event& e) override;

		void Begin();
		void End();

		void BlockEvents(const bool block) { m_BlockEvents = block; }

		static void SetDarkThemeColors();
	private:
		bool m_BlockEvents = true;
	};

}

