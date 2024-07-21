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
#include "Almond/Core/Platform.h"
#include "Almond/Core/Version.h"

#include "Almond/Core/Events/Event.h"
#include "Almond/Core/Events/ApplicationEvent.h"
#include "Almond/Core/Events/KeyEvent.h"
#include "Almond/Core/Events/MouseEvent.h"
#include "Almond/Core/Events/SceneEvents.h"

#include "Almond/Math/AABB.h"
#include "Almond/Math/Ray.h"

#include "imgui/imgui.h"

// --- Almond Render API ------------------------------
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
#include "Almond/Scene/Scene.h"
#include "Almond/Scene/SceneCamera.h"
#include "Almond/Scene/SceneSerializer.h"
#include "Almond/Scene/Components.h"