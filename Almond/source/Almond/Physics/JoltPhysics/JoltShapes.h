#pragma once

#include "Almond/Physics/PhysicsShapes.h"
#include "JoltUtils.h"
#include "JoltMaterial.h"

#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/MutableCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>

namespace Almond
{
    class JoltImmutableCompoundShape : public ImmutableCompoundShape
    {
    public:
        JoltImmutableCompoundShape(const Entity& entity);

        ~JoltImmutableCompoundShape() override
        {
            Destroy();
        }

        void SetMaterial(const ColliderMaterial& material) override;

        void AddShape(const Ref<PhysicsShape>& shape) override;
        void RemoveShape(const Ref<PhysicsShape>& shape) override;
        void Create() override;

        uint32_t GetNumShapes() const override { return 1; }
        void* GetNativeShape(uint32_t index = 0) const override { return m_Shape.GetPtr(); };

        void Destroy() override
        {
        }

    private:
        JPH::Ref<JPH::StaticCompoundShape> m_Shape = nullptr;
        JPH::StaticCompoundShapeSettings m_Settings;
    };

    class JoltMutableCompoundShape : public MutableCompoundShape
    {
    public:
        JoltMutableCompoundShape(const Entity& entity);

        ~JoltMutableCompoundShape() override
        {
            Destroy();
        }

        void SetMaterial(const ColliderMaterial& material) override;

        void AddShape(const Ref<PhysicsShape>& shape) override;
        void RemoveShape(const Ref<PhysicsShape>& shape) override;
        void Create() override;

        uint32_t GetNumShapes() const override { return 1; }
        void* GetNativeShape(uint32_t index = 0) const override { return m_Shape.GetPtr(); };

        void Destroy() override
        {
        }

    private:
        JPH::Ref<JPH::MutableCompoundShape> m_Shape = nullptr;
        JPH::MutableCompoundShapeSettings m_Settings;
    };

    class JoltBoxShape : public BoxShape
    {
    public:
        JoltBoxShape(Entity entity, float totalBodyMass);

        ~JoltBoxShape() override
        {
            Destroy();
        }

        void SetMaterial(const ColliderMaterial& material) override;

        uint32_t GetNumShapes() const override { return 1; }
        void* GetNativeShape(uint32_t index = 0) const override { return m_Shape.GetPtr(); }

        glm::vec3 GetHalfSize() const override
        {
            return JoltUtils::FromJoltVector(
                static_cast<const JPH::BoxShape*>(m_Shape->GetInnerShape())->GetHalfExtent());
        }

        void Destroy() override
        {
        }

    private:
        JoltMaterial* m_Material = nullptr;
        JPH::Ref<JPH::BoxShapeSettings> m_Settings;
        JPH::Ref<JPH::RotatedTranslatedShape> m_Shape = nullptr;
    };

    class JoltSphereShape : public SphereShape
    {
    public:
        JoltSphereShape(Entity entity, float totalBodyMass);

        ~JoltSphereShape() override
        {
            Destroy();
        }

        void SetMaterial(const ColliderMaterial& material) override;

        float GetRadius() const override
        {
            return static_cast<const JPH::CapsuleShape*>(m_Shape->GetInnerShape())->GetRadius();
        }

        uint32_t GetNumShapes() const override { return 1; }
        void* GetNativeShape(uint32_t index = 0) const override { return m_Shape.GetPtr(); }

        void Destroy() override
        {
        }

    private:
        JoltMaterial* m_Material = nullptr;
        JPH::Ref<JPH::SphereShapeSettings> m_Settings;
        JPH::Ref<JPH::RotatedTranslatedShape> m_Shape = nullptr;
    };

    class JoltCapsuleShape : public CapsuleShape
    {
    public:
        JoltCapsuleShape(Entity entity, float totalBodyMass);

        ~JoltCapsuleShape() override
        {
            Destroy();
        }

        void SetMaterial(const ColliderMaterial& material) override;

        float GetRadius() const override
        {
            return static_cast<const JPH::CapsuleShape*>(m_Shape->GetInnerShape())->GetRadius();
        }

        float GetHeight() const override
        {
            return static_cast<const JPH::CapsuleShape*>(m_Shape->GetInnerShape())->GetHalfHeightOfCylinder() * 2.0f;
        }

        uint32_t GetNumShapes() const override { return 1; }
        void* GetNativeShape(uint32_t index = 0) const override { return m_Shape.GetPtr(); }

        void Destroy() override
        {
        }

    private:
        JoltMaterial* m_Material = nullptr;
        JPH::Ref<JPH::CapsuleShapeSettings> m_Settings;
        JPH::Ref<JPH::RotatedTranslatedShape> m_Shape = nullptr;
    };

    class JoltConvexMeshShape : public ConvexMeshShape
    {
    public:
        JoltConvexMeshShape(Entity entity, float totalBodyMass);

        ~JoltConvexMeshShape() override
        {
            Destroy();
        }

        void SetMaterial(const ColliderMaterial& material) override;

        uint32_t GetNumShapes() const override { return 1; }

        void* GetNativeShape(uint32_t index = 0) const override
        {
            AL_CORE_VERIFY(index < 1);
            return m_Shape.GetPtr();
        }

        void Destroy() override
        {
        }

    private:
        JPH::Ref<JPH::ScaledShape> m_Shape;
    };

    class JoltTriangleMeshShape : public TriangleMeshShape
    {
    public:
        JoltTriangleMeshShape(Entity entity);

        ~JoltTriangleMeshShape() override
        {
            Destroy();
        }

        void SetMaterial(const ColliderMaterial& material) override;

        uint32_t GetNumShapes() const override { return m_Shape->GetNumSubShapes(); }

        void* GetNativeShape(uint32_t index = 0) const override
        {
            AL_CORE_VERIFY(index < 1);
            return m_Shape.GetPtr();
        }

        void Destroy() override
        {
        }

    private:
        JPH::Ref<JPH::StaticCompoundShape> m_Shape;
    };
}
