#include "alpch.h"
#include "LibrarySerializer.h"

#include "Almond/Physics/3D/PhysicsSystem.h"
#include "Almond/Physics/3D/PhysicsLayer.h"

#include "Almond/Utils/YAMLSerializationHelpers.h"

#include "yaml-cpp/yaml.h"

#include <filesystem>

namespace Almond
{
	LibrarySerializer::LibrarySerializer(Ref<Library> library)
		: m_Library(library)
	{
	}

	void LibrarySerializer::Serialize(const std::filesystem::path& filepath)
	{
		YAML::Emitter out;
		out << YAML::BeginMap;
		out << YAML::Key << "Library" << YAML::Value;
		{
			out << YAML::BeginMap;
			out << YAML::Key << "Name" << YAML::Value << m_Library->m_Config.Name;
			out << YAML::Key << "AssetDirectory" << YAML::Value << m_Library->m_Config.AssetDirectory;
			out << YAML::Key << "AssetRegistry" << YAML::Value << m_Library->m_Config.AssetRegistryPath;
			out << YAML::Key << "AudioCommandsRegistryPath" << YAML::Value << m_Library->m_Config.AudioCommandsRegistryPath;
			out << YAML::Key << "MeshPath" << YAML::Value << m_Library->m_Config.MeshPath;
			out << YAML::Key << "MeshSourcePath" << YAML::Value << m_Library->m_Config.MeshSourcePath;
			out << YAML::Key << "StartScene" << YAML::Value << m_Library->m_Config.StartScene;
			out << YAML::Key << "AutoSave" << YAML::Value << m_Library->m_Config.EnableAutoSave;
			out << YAML::Key << "AutoSaveInterval" << YAML::Value << m_Library->m_Config.AutoSaveIntervalSeconds;

			out << YAML::Key << "Physics" << YAML::Value;
			{
				out << YAML::BeginMap;

				const auto& physicsSettings = PhysicsSystem::GetSettings();

				out << YAML::Key << "FixedTimestep" << YAML::Value << physicsSettings.FixedTimestep;
				out << YAML::Key << "Gravity" << YAML::Value << physicsSettings.Gravity;
				out << YAML::Key << "BroadphaseAlgorithm" << YAML::Value << static_cast<uint32_t>(physicsSettings.BroadphaseAlgorithm);
				if (physicsSettings.BroadphaseAlgorithm != BroadphaseType::AutomaticBoxPrune)
				{
					out << YAML::Key << "WorldBoundsMin" << YAML::Value << physicsSettings.WorldBoundsMin;
					out << YAML::Key << "WorldBoundsMax" << YAML::Value << physicsSettings.WorldBoundsMax;
					out << YAML::Key << "WorldBoundsSubdivisions" << YAML::Value << physicsSettings.WorldBoundsSubdivisions;
				}
				out << YAML::Key << "FrictionModel" << YAML::Value << static_cast<int>(physicsSettings.FrictionModel);
				out << YAML::Key << "SolverPositionIterations" << YAML::Value << physicsSettings.SolverIterations;
				out << YAML::Key << "SolverVelocityIterations" << YAML::Value << physicsSettings.SolverVelocityIterations;

#ifdef AL_DEBUG
				out << YAML::Key << "DebugOnPlay" << YAML::Value << physicsSettings.DebugOnPlay;
				out << YAML::Key << "DebugType" << YAML::Value << static_cast<int>(physicsSettings.DebugType);
#endif

				// > 1 because of the Default layer
				if (PhysicsLayerManager::GetLayerCount() > 1)
				{
					out << YAML::Key << "Layers";
					out << YAML::Value << YAML::BeginSeq;
					for (const auto& layer : PhysicsLayerManager::GetLayers())
					{
						// Never serialize the Default layer
						if (layer.LayerID == 0) continue;

						out << YAML::BeginMap;
						out << YAML::Key << "Name" << YAML::Value << layer.Name;
						out << YAML::Key << "CollidesWithSelf" << YAML::Value << layer.CollidesWithSelf;
						out << YAML::Key << "CollidesWith" << YAML::Value;
						out << YAML::BeginSeq;
						for (const auto& collidingLayer : PhysicsLayerManager::GetLayerCollisions(layer.LayerID))
						{
							out << YAML::BeginMap;
							out << YAML::Key << "Name" << YAML::Value << collidingLayer.Name;
							out << YAML::EndMap;
						}
						out << YAML::EndSeq;
						out << YAML::EndMap;
					}
					out << YAML::EndSeq;
				}

				out << YAML::EndMap;
			}

			out << YAML::Key << "Log" << YAML::Value;
			{
				out << YAML::BeginMap;
				auto& tags = Log::EnabledTags();
				for (auto& [name, details] : tags)
				{
					if (!name.empty()) // Don't serialize untagged log
					{
						out << YAML::Key << name << YAML::Value;
						out << YAML::BeginMap;
						{
							out << YAML::Key << "Enabled" << YAML::Value << details.Enabled;
							out << YAML::Key << "LevelFilter" << YAML::Value << Log::LevelToString(details.LevelFilter);
							out << YAML::EndMap;
						}
						
					}
				}
				out << YAML::EndMap;
			}

			out << YAML::EndMap;
		}
		out << YAML::EndMap;

		std::ofstream fout(filepath);
		fout << out.c_str();
	}

	bool LibrarySerializer::Deserialize(const std::filesystem::path& filepath)
	{
		PhysicsLayerManager::ClearLayers();
		PhysicsLayerManager::AddLayer("Default");

		std::ifstream stream(filepath);
		AL_CORE_ASSERT(stream);
		std::stringstream strStream;
		strStream << stream.rdbuf();

		YAML::Node data = YAML::Load(strStream.str());
		if (!data["Library"]) return false;

		YAML::Node rootNode = data["Library"];
		if (!rootNode["Name"]) return false;

		auto& config = m_Library->m_Config;
		config.Name = rootNode["Name"].as<std::string>();

		config.AssetDirectory = rootNode["AssetDirectory"].as<std::string>();
		config.AssetRegistryPath = rootNode["AssetRegistry"].as<std::string>();

		if (rootNode["AudioCommandsRegistryPath"])
		{
			config.AudioCommandsRegistryPath = rootNode["AudioCommandsRegistryPath"].as<std::string>();
		}

		config.MeshPath = rootNode["MeshPath"].as<std::string>();
		config.MeshSourcePath = rootNode["MeshSourcePath"].as<std::string>();

		config.DefaultNamespace = rootNode["DefaultNamespace"] ? rootNode["DefaultNamespace"].as<std::string>() : config.Name;
		config.StartScene = rootNode["StartScene"] ? rootNode["StartScene"].as<std::string>() : "";
		
		config.EnableAutoSave = rootNode["AutoSave"].as<bool>(false);
		config.AutoSaveIntervalSeconds = rootNode["AutoSaveInterval"].as<int>(300);

		std::filesystem::path LibraryPath = filepath;
<<<<<<< HEAD
		config.LibraryFileName = LibraryPath.filename().string();
=======
		config.LibraryName = LibraryPath.filename().string();
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		config.LibraryDirectory = LibraryPath.parent_path().string();

		// Physics
		if (auto physicsNode = rootNode["Physics"])
		{
			auto& physicsSettings = PhysicsSystem::GetSettings();

			physicsSettings.FixedTimestep = physicsNode["FixedTimestep"] ? physicsNode["FixedTimestep"].as<float>() : 1.0f / 100.0f;
			physicsSettings.Gravity = physicsNode["Gravity"] ? physicsNode["Gravity"].as<glm::vec3>() : glm::vec3{ 0.0f, -9.81f, 0.0f };
			physicsSettings.BroadphaseAlgorithm = physicsNode["BroadphaseAlgorithm"] ? static_cast<BroadphaseType>(physicsNode["BroadphaseAlgorithm"].as<uint32_t>()) : BroadphaseType::AutomaticBoxPrune;
			if (physicsSettings.BroadphaseAlgorithm != BroadphaseType::AutomaticBoxPrune)
			{
				physicsSettings.WorldBoundsMin = physicsNode["WorldBoundsMin"] ? physicsNode["WorldBoundsMin"].as<glm::vec3>() : glm::vec3(-100.0f);
				physicsSettings.WorldBoundsMax = physicsNode["WorldBoundsMax"] ? physicsNode["WorldBoundsMax"].as<glm::vec3>() : glm::vec3(100.0f);
				physicsSettings.WorldBoundsSubdivisions = physicsNode["WorldBoundsSubdivisions"] ? physicsNode["WorldBoundsSubdivisions"].as<uint32_t>() : 2;
			}
			physicsSettings.FrictionModel = physicsNode["FrictionModel"] ? static_cast<FrictionType>(physicsNode["FrictionModel"].as<int>()) : FrictionType::Patch;
			physicsSettings.SolverIterations = physicsNode["SolverPositionIterations"] ? physicsNode["SolverPositionIterations"].as<uint32_t>() : 8;
			physicsSettings.SolverVelocityIterations = physicsNode["SolverVelocityIterations"] ? physicsNode["SolverVelocityIterations"].as<uint32_t>() : 2;

#ifdef AL_DEBUG
			physicsSettings.DebugOnPlay = physicsNode["DebugOnPlay"] ? physicsNode["DebugOnPlay"].as<bool>() : true;
			physicsSettings.DebugType = physicsNode["DebugType"] ? static_cast<PhysicsDebugType>(physicsNode["DebugType"].as<int>()) : PhysicsDebugType::LiveDebug;
#endif

			auto physicsLayers = physicsNode["Layers"];

			if (!physicsLayers)
			{
				physicsLayers = physicsNode["PhysicsLayers"]; // Temporary fix since I accidentially serialized physics layers under the wrong name until now... Will remove this in a month or so once most Libraries have been changed to the proper name
			}

			if (physicsLayers)
			{
				for (auto layer : physicsLayers)
				{
					PhysicsLayerManager::AddLayer(layer["Name"].as<std::string>(), false);
				}

				for (auto layer : physicsLayers)
				{
					PhysicsLayer& layerInfo = PhysicsLayerManager::GetLayer(layer["Name"].as<std::string>());
					layerInfo.CollidesWithSelf = layer["CollidesWithSelf"].as<bool>(true);

					if (auto collidesWith = layer["CollidesWith"])
					{
						for (auto collisionLayer : collidesWith)
						{
							const auto& otherLayer = PhysicsLayerManager::GetLayer(collisionLayer["Name"].as<std::string>());
							PhysicsLayerManager::SetLayerCollision(layerInfo.LayerID, otherLayer.LayerID, true);
						}
					}
				}
			}
		}

		// Log
		if (auto logNode = rootNode["Log"])
		{
			auto& tags = Log::EnabledTags();
			for (auto node : logNode)
			{
				std::string name = node.first.as<std::string>();
				auto& details = tags[name];
				details.Enabled = node.second["Enabled"].as<bool>();
				details.LevelFilter = Log::LevelFromString(node.second["LevelFilter"].as<std::string>());
			}
		}

		m_Library->OnDeserialized();
		return true;
	}
}
