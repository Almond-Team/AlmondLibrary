#pragma once

#include "Almond/Core/Ref.h"
#include "Almond/Scene/Scene.h"
#include "Almond/Library/Library.h"
#include "Almond/Events/Event.h"

namespace Almond
{
	class EditorPanel : public RefCounted
	{
	public:
		virtual ~EditorPanel() {}

		virtual void OnImGuiRender(bool& isOpen) = 0;
		virtual void OnEvent(Event& e) {}
		virtual void OnLibraryChanged(const Ref<Library>& project) {}
		virtual void SetSceneContext(const Ref<Scene>& context) {}
	};
}
