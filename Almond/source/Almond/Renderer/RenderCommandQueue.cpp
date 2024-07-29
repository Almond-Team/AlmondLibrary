#include "alpch.h"
#include "RenderCommandQueue.h"

#include "Almond/Core/RenderThread.h"
#include "Almond/Math/Math.h"

#define AL_RENDER_TRACE(...) AL_CORE_TRACE(__VA_ARGS__)

namespace Almond
{
    RenderCommandQueue::RenderCommandQueue()
    {
        m_CommandBuffer = hnew uint8_t[10 * 1024 * 1024]; // 10mb buffer
        m_CommandBufferPtr = m_CommandBuffer;
        memset(m_CommandBuffer, 0, 10 * 1024 * 1024);
    }

    RenderCommandQueue::~RenderCommandQueue()
    {
        delete[] m_CommandBuffer;
    }

    void* RenderCommandQueue::Allocate(RenderCommandFn fn, uint32_t size)
    {
        // NOTE(Yan): for debugging
        // AL_CORE_VERIFY(!RenderThread::IsCurrentThreadRT());

        *reinterpret_cast<RenderCommandFn*>(m_CommandBufferPtr) = fn;
        m_CommandBufferPtr += alignof(RenderCommandFn);

        *reinterpret_cast<uint32_t*>(m_CommandBufferPtr) = size;
        m_CommandBufferPtr += Math::RoundUp(sizeof(uint32_t), alignof(RenderCommandFn));

        void* memory = m_CommandBufferPtr;
        m_CommandBufferPtr += Math::RoundUp<size_t>(size, alignof(RenderCommandFn));

        m_CommandCount++;
        return memory;
    }

    void RenderCommandQueue::Execute()
    {
        //AL_RENDER_TRACE("RenderCommandQueue::Execute -- {0} commands, {1} bytes", m_CommandCount, (m_CommandBufferPtr - m_CommandBuffer));

        byte* buffer = m_CommandBuffer;

        for (uint32_t i = 0; i < m_CommandCount; i++)
        {
            RenderCommandFn function = *reinterpret_cast<RenderCommandFn*>(buffer);
            buffer += sizeof(RenderCommandFn);

            uint32_t size = *reinterpret_cast<uint32_t*>(buffer);
            buffer += Math::RoundUp(sizeof(uint32_t), alignof(RenderCommandFn));
            function(buffer);
            buffer += Math::RoundUp<size_t>(size, alignof(RenderCommandFn));
        }

        m_CommandBufferPtr = m_CommandBuffer;
        m_CommandCount = 0;
    }
}
