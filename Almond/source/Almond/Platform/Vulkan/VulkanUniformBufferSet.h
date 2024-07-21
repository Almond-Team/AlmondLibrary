#pragma once

#include "Almond/Renderer/UniformBufferSet.h"

#include <map>

namespace Almond
{
    class VulkanUniformBufferSet : public UniformBufferSet
    {
    public:
        VulkanUniformBufferSet(uint32_t size, uint32_t framesInFlight)
            : m_FramesInFlight(framesInFlight)
        {
            if (framesInFlight == 0)
                m_FramesInFlight = Renderer::GetConfig().FramesInFlight;

            for (uint32_t frame = 0; frame < m_FramesInFlight; frame++)
                m_UniformBuffers[frame] = UniformBuffer::Create(size);
        }

        ~VulkanUniformBufferSet() override
        {
        }

        virtual Ref<UniformBuffer> Get() override
        {
            uint32_t frame = Renderer::GetCurrentFrameIndex();
            return Get(frame);
        }

        virtual Ref<UniformBuffer> RT_Get() override
        {
            uint32_t frame = Renderer::RT_GetCurrentFrameIndex();
            return Get(frame);
        }

        virtual Ref<UniformBuffer> Get(uint32_t frame) override
        {
            AL_CORE_ASSERT(m_UniformBuffers.contains(frame));
            return m_UniformBuffers.at(frame);
        }

        virtual void Set(Ref<UniformBuffer> uniformBuffer, uint32_t frame = 0) override
        {
            m_UniformBuffers[frame] = uniformBuffer;
        }

    private:
        uint32_t m_FramesInFlight = 0;
        std::map<uint32_t, Ref<UniformBuffer>> m_UniformBuffers;
    };
}
