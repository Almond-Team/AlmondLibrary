#include "alpch.h"
#include "RendererStats.h"

namespace Almond::RendererUtils
{
    static ResourceAllocationCounts s_ResourceAllocationCounts;

    ResourceAllocationCounts& GetResourceAllocationCounts()
    {
        return s_ResourceAllocationCounts;
    }
}
