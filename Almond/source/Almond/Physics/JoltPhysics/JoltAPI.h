#pragma once

#include "Almond/Physics/PhysicsAPI.h"

#ifdef AL_ENABLE_ASSERTS
#define JPH_ENABLE_ASSERTS
#endif

#include <Jolt/Jolt.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/Profiler.h>

namespace Almond
{
    class JoltAPI : public PhysicsAPI
    {
    public:
        JoltAPI();
        ~JoltAPI() override;

        void Init() override;
        void Shutdown() override;

        JPH::TempAllocator* GetTempAllocator() const;
        JPH::JobSystemThreadPool* GetJobThreadPool() const;

        const std::string& GetLastErrorMessage() const override;
        Ref<PhysicsScene> CreateScene(const Ref<Scene>& scene) const override;

        Ref<MeshCookingFactory> GetMeshCookingFactory() const override;
        Ref<PhysicsCaptureManager> GetCaptureManager() const override;
    };
}
