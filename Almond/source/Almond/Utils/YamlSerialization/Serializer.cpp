#include "alpch.h"
#include "Serializer.h"

#include <fstream>
#include <yaml-cpp/yaml.h>

#define GET_VARIABLE_NAME(x) #x

namespace YAML
{
	template<>
	struct convert<glm::vec2>
	{
		static Node encode(const glm::vec2& rhs)
		{
			Node node;
			node.push_back(rhs.x);
			node.push_back(rhs.y);
			node.SetStyle(EmitterStyle::Flow);
			return node;
		}

		static bool decode(const Node& node, glm::vec2& rhs)
		{
			if (!node.IsSequence() || node.size() != 2)
				return false;

			rhs.x = node[0].as<float>();
			rhs.y = node[1].as<float>();
			return true;
		}
	};

	template<>
	struct convert<glm::vec3>
	{
		static Node encode(const glm::vec3& rhs)
		{
			Node node;
			node.push_back(rhs.x);
			node.push_back(rhs.y);
			node.push_back(rhs.z);
			return node;
		}

		static bool decode(const Node& node, glm::vec3& rhs)
		{
			if (!node.IsSequence() || node.size() != 3) return false;
			rhs.x = node[0].as<float>();
			rhs.y = node[1].as<float>();
			rhs.z = node[2].as<float>();
			return true;
		}
	};

	template<>
	struct convert<glm::vec4>
	{
		static Node encode(const glm::vec4& rhs)
		{
			Node node;
			node.push_back(rhs.x);
			node.push_back(rhs.y);
			node.push_back(rhs.z);
			node.push_back(rhs.w);
			return node;
		}

		static bool decode(const Node& node, glm::vec4& rhs)
		{
			if (!node.IsSequence() || node.size() != 4) return false;
			rhs.x = node[0].as<float>();
			rhs.y = node[1].as<float>();
			rhs.z = node[2].as<float>();
			rhs.w = node[3].as<float>();
			return true;
		}
	};
}

YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec2& v)
{
	out << YAML::Flow;
	out << YAML::BeginSeq << v.x << v.y << YAML::EndSeq;
	return out;
}

YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec3& v)
{
	out << YAML::Flow;
	out << YAML::BeginSeq << v.x << v.y << v.z << YAML::EndSeq;
	return out;
}

YAML::Emitter& operator<<(YAML::Emitter& out, const glm::vec4& v)
{
	out << YAML::Flow;
	out << YAML::BeginSeq << v.x << v.y << v.z << v.w << YAML::EndSeq;
	return out;
}

template<typename T>
YAML::Emitter& operator<<(YAML::Emitter& out, T v)
{
	if (std::is_integral_v<T>)
	{
		return out.WriteIntegralType(v);
	}
	else
	{
		return out.Write(v.string());
	}
}

template <>
inline std::filesystem::path YAML::Node::as() const {
	if (!m_isValid)
		throw InvalidNode(m_invalidKey);
	return { as_if<std::string, void>(*this)() };
}


namespace Almond
{
	template <typename U, typename T>
	void Serializer::Serialize(const std::unordered_map<U, T>& value, const std::string& filepath)
	{
		YAML::Emitter out;
		out << YAML::BeginMap;
		out << YAML::Key << "Map" << YAML::Value << GET_VARIABLE_NAME(value);
		out << YAML::Key << "Keys-Values" << YAML::Value << YAML::BeginSeq;
		uint16_t i = 0;
		for (auto& [k, v] : value)
		{
			out << YAML::BeginMap;
			out << YAML::Key << "Key-Value" << YAML::Value << i;
			out << YAML::Key << "Key" << YAML::Value << k;
			out << YAML::Key << "Value" << YAML::Value << v;
			out << YAML::EndMap;
			i++;
		}
		out << YAML::EndSeq;
		out << YAML::EndMap;

		std::ofstream fout(filepath);
		fout << out.c_str();
	}

	template <typename U, typename T>
	bool Serializer::Deserialize(std::unordered_map<U, T>& out, const std::filesystem::path& filepath)
	{
		if (!exists(filepath)) return false;

		std::ifstream stream(filepath);
		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node data = YAML::Load(strStream.str());
		if (!data["Map"]) return false;

		std::unordered_map<U, T> map1;

		if (auto entities = data["Keys-Values"])
		{
			for (auto entity : entities)
			{
				auto name = entity["Key"].as<U>();
				auto value = entity["Value"].as<T>();
				map1.emplace(name, value);
			}
		}

		out = map1;

		return true;
	}

	template void Serializer::Serialize(const std::unordered_map<std::string, std::filesystem::path>& map, const std::string& filepath);
	template bool Serializer::Deserialize(std::unordered_map<std::string, std::filesystem::path>& map, const std::filesystem::path& filepath);
}

//
// using namespace Almond;
//
// static void SerializeEntity(YAML::Emitter& out, Entity entity)
// {
// 	AL_CORE_ASSERT(entity.HasComponent<IDComponent>())
//
// 	out << YAML::BeginMap;
// 	out << YAML::Key << "Entity" << YAML::Value << entity.GetUUID();
//
// 	if (entity.HasComponent<TagComponent>())
// 	{
// 		out << YAML::Key << "TagComponent";
// 		out << YAML::BeginMap;
// 		const auto& tag = entity.GetComponent<TagComponent>().Tag;
// 		out << YAML::Key << "Tag" << YAML::Value << tag;
// 		out << YAML::EndMap;
// 	}
//
// 	if (entity.HasComponent<TransformComponent>())
// 	{
// 		out << YAML::Key << "TransformComponent";
// 		out << YAML::BeginMap;
// 		const auto& [translation, rotation, scale] = entity.GetComponent<TransformComponent>();
// 		out << YAML::Key << "Translation" << YAML::Value << translation;
// 		out << YAML::Key << "Rotation" << YAML::Value << rotation;
// 		out << YAML::Key << "Scale" << YAML::Value << scale;
// 		out << YAML::EndMap;
// 	}
//
// 	if (entity.HasComponent<CameraComponent>())
// 	{
// 		out << YAML::Key << "CameraComponent";
// 		out << YAML::BeginMap;
// 		const auto& cc = entity.GetComponent<CameraComponent>();
// 		const auto& camera = entity.GetComponent<CameraComponent>().Camera;
// 		out << YAML::Key << "Camera" << YAML::Value;
// 		out << YAML::BeginMap;
// 		out << YAML::Key << "ProjectionType" << YAML::Value << static_cast<int>(camera.GetProjectionType());
// 		out << YAML::Key << "PerspectiveFOV" << YAML::Value << camera.GetPerspectiveVerticalFOV();
// 		out << YAML::Key << "PerspectiveNear" << YAML::Value << camera.GetPerspectiveNearClip();
// 		out << YAML::Key << "PerspectiveFar" << YAML::Value << camera.GetPerspectiveFarClip();
// 		out << YAML::Key << "OrthographicSize" << YAML::Value << camera.GetOrthographicSize();
// 		out << YAML::Key << "OrthographicNear" << YAML::Value << camera.GetOrthographicNearClip();
// 		out << YAML::Key << "OrthographicFar" << YAML::Value << camera.GetOrthographicFarClip();
// 		out << YAML::EndMap;
//
// 		out << YAML::Key << "Primary" << YAML::Value << cc.Primary;
// 		out << YAML::Key << "FixedAspectRatio" << YAML::Value << cc.FixedAspectRatio;
// 		out << YAML::EndMap;
// 	}
//
// 	if (entity.HasComponent<SpriteRendererComponent>())
// 	{
// 		out << YAML::Key << "SpriteRendererComponent";
// 		out << YAML::BeginMap;
// 		const auto& src = entity.GetComponent<SpriteRendererComponent>();
// 		out << YAML::Key << "Color" << YAML::Value << src.Color;
// 		if (src.Texture)
// 		{
// 			out << YAML::Key << "TexturePath" << YAML::Value << src.Texture->GetPath();
// 		}
// 		out << YAML::Key << "TilingFactor" << YAML::Value << src.TilingFactor;
// 		out << YAML::EndMap;
// 	}
//
// 	if (entity.HasComponent<Rigidbody2DComponent>())
// 	{
// 		out << YAML::Key << "Rigidbody2DComponent";
// 		out << YAML::BeginMap;
// 		const auto& rb2dComponent = entity.GetComponent<Rigidbody2DComponent>();
// 		out << YAML::Key << "BodyType" << YAML::Value << RigidBody2DBodyTypeToString(rb2dComponent.Type);
// 		out << YAML::Key << "FixedRotation" << YAML::Value << rb2dComponent.FixedRotation;
// 		out << YAML::EndMap;
// 	}
//
// 	if (entity.HasComponent<BoxCollider2DComponent>())
// 	{
// 		out << YAML::Key << "BoxCollider2DComponent";
// 		out << YAML::BeginMap;
// 		const auto& bc2dComponent = entity.GetComponent<BoxCollider2DComponent>();
// 		out << YAML::Key << "Offset" << YAML::Value << bc2dComponent.Offset;
// 		out << YAML::Key << "Size" << YAML::Value << bc2dComponent.Size;
// 		out << YAML::Key << "Density" << YAML::Value << bc2dComponent.Density;
// 		out << YAML::Key << "Friction" << YAML::Value << bc2dComponent.Friction;
// 		out << YAML::Key << "Restitution" << YAML::Value << bc2dComponent.Restitution;
// 		out << YAML::Key << "RestitutionThreshold" << YAML::Value << bc2dComponent.RestitutionThreshold;
// 		out << YAML::EndMap;
// 	}
//
// 	out << YAML::EndMap;
// }
//
// void SceneSerializer::Serialize(const std::string& filepath)
// {
// 	YAML::Emitter out;
// 	out << YAML::BeginMap;
// 	out << YAML::Key << "Scene" << YAML::Value << "Untitled";
// 	out << YAML::Key << "Entities" << YAML::Value << YAML::BeginSeq;
// 	m_Scene->m_Registry.each([&](auto entityID)
// 		{
// 			const Entity entity = { entityID, m_Scene.get() };
// 			if (!entity) return;
//
// 			SerializeEntity(out, entity);
// 		});
// 	out << YAML::EndSeq;
// 	out << YAML::EndMap;
//
// 	std::ofstream fout(filepath);
// 	fout << out.c_str();
// }
//
// bool SceneSerializer::Deserialize(const std::string& filepath)
// {
// 	std::ifstream stream(filepath);
// 	std::stringstream strStream;
// 	strStream << stream.rdbuf();
//
// 	YAML::Node data = YAML::Load(strStream.str());
// 	if (!data["Scene"]) return false;
//
// 	auto sceneName = data["Scene"].as<std::string>();
// 	AL_CORE_TRACE("Deserializing scene '{0}'", sceneName);
//
// 	if (auto entities = data["Entities"])
// 	{
// 		for (auto entity : entities)
// 		{
// 			auto uuid = entity["Entity"].as<uint64_t>();
//
// 			std::string name;
// 			if (auto tagComp = entity["TagComponent"])
// 			{
// 				name = tagComp["Tag"].as<std::string>();
// 			}
// 			AL_CORE_TRACE("Deserializing entity with ID = {0}, name ='{1}'", uuid, name);
//
// 			Entity deserializedEntity = m_Scene->CreateEntityWithUUID(uuid, name);
//
// 			if (auto transformComp = entity["TransformComponent"])
// 			{
// 				auto& tc = deserializedEntity.GetComponent<TransformComponent>();
// 				tc.Translation = transformComp["Translation"].as<glm::vec3>();
// 				tc.Rotation = transformComp["Rotation"].as<glm::vec3>();
// 				tc.Scale = transformComp["Scale"].as<glm::vec3>();
// 			}
//
// 			if (auto cameraComp = entity["CameraComponent"])
// 			{
// 				auto& cc = deserializedEntity.AddComponent<CameraComponent>();
// 				auto cameraProps = cameraComp["Camera"];
// 				cc.Camera.SetProjectionType(static_cast<SceneCamera::ProjectionType>(cameraProps["ProjectionType"].as<int>()));
//
// 				cc.Camera.SetPerspectiveVerticalFOV(cameraProps["PerspectiveFOV"].as<float>());
// 				cc.Camera.SetPerspectiveNearClip(cameraProps["PerspectiveNear"].as<float>());
// 				cc.Camera.SetPerspectiveFarClip(cameraProps["PerspectiveFar"].as<float>());
//
// 				cc.Camera.SetOrthographicSize(cameraProps["OrthographicSize"].as<float>());
// 				cc.Camera.SetOrthographicNearClip(cameraProps["OrthographicNear"].as<float>());
// 				cc.Camera.SetOrthographicFarClip(cameraProps["OrthographicFar"].as<float>());
//
// 				cc.Primary = cameraComp["Primary"].as<bool>();
// 				cc.FixedAspectRatio = cameraComp["FixedAspectRatio"].as<bool>();
// 			}
//
// 			if (auto spriteRendererComponent = entity["SpriteRendererComponent"])
// 			{
// 				auto& src = deserializedEntity.AddComponent<SpriteRendererComponent>();
// 				src.Color = spriteRendererComponent["Color"].as<glm::vec4>();
// 				if (spriteRendererComponent["TexturePath"])
// 				{
// 					src.Texture = Texture2D::Create(spriteRendererComponent["TexturePath"].as<std::string>());
// 				}
//
// 				if (spriteRendererComponent["TilingFactor"])
// 				{
// 					src.TilingFactor = spriteRendererComponent["TilingFactor"].as<float>();
// 				}
// 			}
//
// 			if (auto rigidbody2DComponent = entity["Rigidbody2DComponent"])
// 			{
// 				auto& rb2d = deserializedEntity.AddComponent<Rigidbody2DComponent>();
// 				rb2d.Type = RigidBody2DBodyTypeFromString(rigidbody2DComponent["BodyType"].as<std::string>());
// 				rb2d.FixedRotation = rigidbody2DComponent["FixedRotation"].as<bool>();
// 			}
//
// 			if (auto boxCollider2DComponent = entity["BoxCollider2DComponent"])
// 			{
// 				auto& bc2d = deserializedEntity.AddComponent<BoxCollider2DComponent>();
// 				bc2d.Offset = boxCollider2DComponent["Offset"].as<glm::vec2>();
// 				bc2d.Size = boxCollider2DComponent["Size"].as<glm::vec2>();
// 				bc2d.Density = boxCollider2DComponent["Density"].as<float>();
// 				bc2d.Friction = boxCollider2DComponent["Friction"].as<float>();
// 				bc2d.Restitution = boxCollider2DComponent["Restitution"].as<float>();
// 				bc2d.RestitutionThreshold = boxCollider2DComponent["RestitutionThreshold"].as<float>();
// 			}
// 		}
// 	}
//
// 	return true;
// }
