#pragma once

#include <unordered_map>

#include "AssetTypes.h"

namespace Almond
{
	inline static std::unordered_map<std::string, AssetType> s_AssetExtensionMap =
	{
		// Almond types
		{ ".alscene", AssetType::Scene },
		{ ".almesh", AssetType::Mesh },
		{ ".almesh", AssetType::StaticMesh },
		{ ".almesh", AssetType::SkeletalMesh },
		{ ".almaterial", AssetType::Material },
		{ ".alprefab", AssetType::Prefab },
		{ ".alsoundc", AssetType::SoundConfig },
		{ ".alpm", AssetType::PhysicsMat },

		// Meshes
		{ ".fbx", AssetType::MeshSource },
		{ ".gltf", AssetType::MeshSource },
		{ ".glb", AssetType::MeshSource },
		{ ".obj", AssetType::MeshSource },

		// Textures
		{ ".png", AssetType::Texture },
		{ ".jpg", AssetType::Texture },
		{ ".jpeg", AssetType::Texture },
		{ ".hdr", AssetType::EnvMap },

		// Audio
		{ ".wav", AssetType::Audio },
		{ ".ogg", AssetType::Audio },

		// Fonts
		{ ".ttf", AssetType::Font },
		{ ".ttc", AssetType::Font },
		{ ".otf", AssetType::Font },

		// Mesh Collider
		{ ".almc", AssetType::MeshCollider },

		// Graphs
		{ ".sound_graph", AssetType::SoundGraphSound }
	};
}
