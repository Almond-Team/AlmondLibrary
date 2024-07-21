#pragma once

#include "Almond/Scene/Entity.h"

namespace Almond
{
    enum class ShapeType { Box, Sphere, Capsule, ConvexMesh, TriangleMesh, CompoundShape, MutableCompoundShape, LAST };

    namespace ShapeUtils
    {
        constexpr size_t MaxShapeTypes = static_cast<size_t>(ShapeType::LAST);

        inline const char* ShapeTypeToString(ShapeType type)
        {
            switch (type)
            {
                case ShapeType::CompoundShape: return "CompoundShape";
                case ShapeType::MutableCompoundShape: return "MutableCompoundShape";
                case ShapeType::Box: return "Box";
                case ShapeType::Sphere: return "Sphere";
                case ShapeType::Capsule: return "Capsule";
                case ShapeType::ConvexMesh: return "ConvexMesh";
                case ShapeType::TriangleMesh: return "TriangleMesh";
            }

            AL_CORE_VERIFY(false);
            return "";
        }
    }

    class PhysicsShape : public RefCounted
    {
    public:
        ~PhysicsShape() override = default;

        virtual uint32_t GetNumShapes() const = 0;
        virtual void* GetNativeShape(uint32_t index = 0) const = 0;

        virtual void SetMaterial(const ColliderMaterial& material) = 0;

        virtual void Destroy() = 0;

        Entity GetEntity() const { return m_Entity; }
        ShapeType GetType() const { return m_Type; }

    protected:
        PhysicsShape(ShapeType type, const Entity& entity)
            : m_Entity(entity), m_Type(type)
        {
        }

        Entity m_Entity;

    private:
        ShapeType m_Type;
    };

    class CompoundShape : public PhysicsShape
    {
    public:
        CompoundShape(const Entity& entity, const bool isImmutable)
            : PhysicsShape(isImmutable ? ShapeType::CompoundShape : ShapeType::MutableCompoundShape, entity)
        {
        }

        ~CompoundShape() override = default;

        virtual void AddShape(const Ref<PhysicsShape>& shape) = 0;
        virtual void RemoveShape(const Ref<PhysicsShape>& shape) = 0;
        virtual void Create() = 0;
    };

    class ImmutableCompoundShape : public CompoundShape
    {
    public:
        ImmutableCompoundShape(const Entity& entity)
            : CompoundShape(entity, true)
        {
        }

        ~ImmutableCompoundShape() override = default;

        static Ref<ImmutableCompoundShape> Create(Entity entity);
    };

    class MutableCompoundShape : public CompoundShape
    {
    public:
        MutableCompoundShape(const Entity& entity)
            : CompoundShape(entity, false)
        {
        }

        ~MutableCompoundShape() override = default;

        static Ref<MutableCompoundShape> Create(Entity entity);
    };

    class BoxShape : public PhysicsShape
    {
    public:
        BoxShape(const Entity& entity)
            : PhysicsShape(ShapeType::Box, entity)
        {
        }

        ~BoxShape() override = default;

        virtual glm::vec3 GetHalfSize() const = 0;

        static Ref<BoxShape> Create(Entity entity, float totalBodyMass);
    };

    class SphereShape : public PhysicsShape
    {
    public:
        SphereShape(const Entity& entity)
            : PhysicsShape(ShapeType::Sphere, entity)
        {
        }

        ~SphereShape() override = default;

        virtual float GetRadius() const = 0;

        static Ref<SphereShape> Create(Entity entity, float totalBodyMass);
    };

    class CapsuleShape : public PhysicsShape
    {
    public:
        CapsuleShape(const Entity& entity)
            : PhysicsShape(ShapeType::Capsule, entity)
        {
        }

        ~CapsuleShape() override = default;

        virtual float GetRadius() const = 0;

        virtual float GetHeight() const = 0;

        static Ref<CapsuleShape> Create(Entity entity, float totalBodyMass);
    };

    class ConvexMeshShape : public PhysicsShape
    {
    public:
        ConvexMeshShape(const Entity& entity)
            : PhysicsShape(ShapeType::ConvexMesh, entity)
        {
        }

        ~ConvexMeshShape() override = default;

        static Ref<ConvexMeshShape> Create(Entity entity, float totalBodyMass);
    };

    class TriangleMeshShape : public PhysicsShape
    {
    public:
        TriangleMeshShape(const Entity& entity)
            : PhysicsShape(ShapeType::TriangleMesh, entity)
        {
        }

        ~TriangleMeshShape() override = default;

        static Ref<TriangleMeshShape> Create(Entity entity);
    };
}
