#pragma once

#include "Almond/Asset/Asset.h"

namespace Almond {

    class MeshFactory
    {
    public:
        static AssetHandle CreateBox(const glm::vec3& size);
        static AssetHandle CreateSphere(float radius);
        static AssetHandle CreateCapsule(float radius, float height);
    };

}
