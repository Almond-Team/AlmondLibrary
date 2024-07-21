#include "alpch.h"
#include "NodeGraphUtils.h"
#include "Nodes.h"
#include "Almond/Reflection/TypeName.h"

namespace Almond::Utils
{
    std::string GetTypeName(const choc::value::Value& v)
    {
        bool isArray = v.isArray();
        choc::value::Type type = isArray ? v.getType().getElementType() : v.getType();

        if (type.isFloat()) return "Float";
        if (type.isInt32()) return "Int";
        if (type.isBool()) return "Bool";
        if (type.isString()) return "String";
        if (type.isVoid()) return "Trigger";
        if (IsAssetHandle<AssetType::Audio>(type)) return "AudioAsset";
        if (IsAssetHandle<AssetType::Animation>(type)) return "AnimationAsset";
        if (IsAssetHandle<AssetType::Skeleton>(type)) return "SkeletonAsset";
        if (type.isObjectWithClassName(type::type_name<glm::vec3>())) return "Vec3";
        AL_CORE_ERROR("Custom object type encountered.  This needs to be handled!");

        return "invalid";
    }


    choc::value::Type GetTypeFromName(const std::string_view name)
    {
        if (name == "Float") return choc::value::Type::createFloat32();
        if (name == "Int") return choc::value::Type::createInt32();
        if (name == "Bool") return choc::value::Type::createBool();
        if (name == "String") return choc::value::Type::createString();
        if (name == "Trigger") return choc::value::Type();
        if (name == "AudioAsset") return CreateAssetHandleType<AssetType::Audio>();
        if (name == "AnimationAsset") return CreateAssetHandleType<AssetType::Animation>();
        if (name == "SkeletonAsset") return CreateAssetHandleType<AssetType::Skeleton>();
        if (name == "Vec3") return ValueFrom(glm::vec3{}).getType();
        AL_CORE_ERROR("Unsupported type");
        return choc::value::Type::createInt32();
    }
}
