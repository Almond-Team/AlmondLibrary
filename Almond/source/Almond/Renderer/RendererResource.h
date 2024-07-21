#pragma once

#include "Almond/Asset/Asset.h"

namespace Almond
{
    using ResourceDescriptorInfo = void*;

    class RendererResource : public Asset
    {
    public:
        virtual ResourceDescriptorInfo GetDescriptorInfo() const = 0;
    };
}
