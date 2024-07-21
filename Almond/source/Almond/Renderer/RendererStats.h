#pragma once

namespace Almond::RendererUtils
{
    struct ResourceAllocationCounts
    {
        uint32_t Samplers = 0;
    };

    ResourceAllocationCounts& GetResourceAllocationCounts();
}
