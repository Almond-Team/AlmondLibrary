#pragma once

#include "Almond/Physics/PhysicsAPI.h"

#ifdef AL_ENABLE_ASSERTS
    #define JPH_ENABLE_ASSERTS
#endif

#include <Jolt/Jolt.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>

namespace Almond
{
    class JoltAPI : public PhysicsAPI
    {
    public:
        JoltAPI();
        ~JoltAPI();

        virtual void Init() override;
        virtual void Shutdown() override;

        [[nodiscard]] JPH::TempAllocator* GetTempAllocator() const;
        [[nodiscard]] JPH::JobSystemThreadPool* GetJobThreadPool() const;

        [[nodiscard]] virtual const std::string& GetLastErrorMessage() const override;
        [[nodiscard]] virtual Ref<PhysicsScene> CreateScene(const Ref<Scene>& scene) const override;

        [[nodiscard]] virtual Ref<MeshCookingFactory> GetMeshCookingFactory() const override;
        [[nodiscard]] virtual Ref<PhysicsCaptureManager> GetCaptureManager() const override;
    };
}
