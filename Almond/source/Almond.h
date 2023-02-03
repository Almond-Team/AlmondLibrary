//
// Note:	this file is to be included in client applications ONLY
//			NEVER include this file anywhere in the engine codebase
//
#pragma once

#include "Almond/Core/Application.h"
#include "Almond/Core/Logger/Log.h"
#include "Almond/Core/Input.h"
#include "Almond/Core/TimeStep.h"
#include "Almond/Core/Timer.h"

#include "Almond/Events/Event.h"
#include "Almond/Events/ApplicationEvent.h"
#include "Almond/Events/KeyEvent.h"
#include "Almond/Events/MouseEvent.h"
#include "Almond/Events/SceneEvents.h"

#include "Almond/Math/AABB.h"
#include "Almond/Math/Ray.h"

#include "imgui/imgui.h"

<<<<<<< HEAD
// --- Almond Render API ------------------------------
=======
// --- Hazel Render API ------------------------------
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
#include "Almond/Renderer/Renderer.h"
#include "Almond/Renderer/SceneRenderer.h"
#include "Almond/Renderer/RenderPass.h"
#include "Almond/Renderer/Framebuffer.h"
#include "Almond/Renderer/VertexBuffer.h"
#include "Almond/Renderer/IndexBuffer.h"
#include "Almond/Renderer/Pipeline.h"
#include "Almond/Renderer/Texture.h"
#include "Almond/Renderer/Shader.h"
#include "Almond/Renderer/Mesh.h"
#include "Almond/Renderer/Camera.h"
#include "Almond/Renderer/Material.h"
// ---------------------------------------------------

// Scenes
#include "Almond/Scene/Entity.h"
#include "Almond/Scene/Scene.h"
#include "Almond/Scene/SceneSerializer.h"
#include "Almond/Scene/Components.h"