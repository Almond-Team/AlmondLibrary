#pragma once

#include "Almond/Renderer/Shader.h"
#include "Almond/Renderer/RenderCommandBuffer.h"

namespace Almond {

	class PipelineCompute : public RefCounted
	{
	public:
		virtual void Begin(Ref<RenderCommandBuffer> renderCommandBuffer = nullptr) = 0;
		virtual void RT_Begin(Ref<RenderCommandBuffer> renderCommandBuffer = nullptr) = 0;
		virtual void End() = 0;

		virtual Ref<Shader> GetShader() = 0;

		static Ref<PipelineCompute> Create(Ref<Shader> computeShader);
	};
}

