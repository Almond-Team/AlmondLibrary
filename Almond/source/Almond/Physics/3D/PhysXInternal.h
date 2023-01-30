#pragma once

#include <PhysX/PxPhysicsAPI.h>
#include <PhysX/extensions/PxExtensionsAPI.h>

namespace Almond
{

    class PhysicsErrorCallback : public physx::PxErrorCallback
    {
    public:
        virtual void reportError(physx::PxErrorCode::Enum code, const char* message, const char* file, int line) override;
    };

    class PhysicsAssertHandler : public physx::PxAssertHandler
    {
        virtual void operator()(const char* exp, const char* file, int line, bool& ignore) override;
    };

    class PhysXInternal
    {
    public:
        static void Initialize();
        static void Shutdown();

        static physx::PxFoundation& GetFoundation();
        static physx::PxPhysics& GetPhysXSDK();
        static physx::PxCpuDispatcher* GetCPUDispatcher();
        static physx::PxDefaultAllocator& GetAllocator();
        static const std::string& GetLastErrorMessage();

        static physx::PxFilterFlags FilterShader(physx::PxFilterObjectAttributes attributes0, const physx::PxFilterData& filterData0, physx::PxFilterObjectAttributes attributes1,
                                                 const physx::PxFilterData& filterData1, physx::PxPairFlags&& pairFlags, const void* constantBlock, physx::PxU32 constantBlockSize);
    };

}
