#pragma once

#include "Almond/Core/UUID.h"

#include <imgui.h>
#include "choc/containers/choc_Value.h"

#include <map>
#include <utility>

namespace Almond
{
	//? These enums should probably be Graph type specific.
	//? For now stacking them all here

	//? not used yet
	enum class ValueType
	{
		Bool,
		Int,
		Float,
		Audio,
		String,
		WaveRef,
		Function
	};

	//! Add your custom pin / value types
	//! Don't forget to add to/from string functions in GraphSerializer.cpp
	enum class PinType
	{
		Flow,
		Bool,
		Int,
		Float,
		Audio,
		String,
		Object,
		Function,
		Delegate
	};

	enum class PinKind
	{
		Output,
		Input
	};

	enum class StorageKind
	{
		Value = 0,
		Array
	};

	//! Add your custom Node types
	//! Don't forget to add to/from string functions in GraphSerializer.cpp
	enum class NodeType
	{
		Blueprint,
		Simple,
		Comment
	};

	//! Set colour for your pin / value types
	inline ImColor GetIconColor(PinType type)
	{
		switch (type)
		{
			case PinType::Flow:     return {200, 200, 200};
			case PinType::Bool:     return {220, 48, 48};
			case PinType::Int:      return {68, 201, 156};
			case PinType::Float:    return {147, 226, 74};
			case PinType::Audio:    return {102, 204, 163};
			case PinType::String:   return {194, 75, 227};
			case PinType::Object:   return {51, 150, 215};
			case PinType::Function: return {200, 200, 200};
			case PinType::Delegate: return {255, 48, 48};
		}
	};

	/*static choc::value::Value CreateAssetRefObject(uint64_t handle = 0)
	{
		return choc::value::createObject("AssetHandle",
										 "TypeName", "AssetHandle",
										 "Value", std::to_string(handle));
	}*/

	//=================================================================
	struct Node;

	struct Pin
	{
		UUID ID;
		UUID NodeID;
		std::string Name;
		PinType     Type;
		PinKind     Kind;
		StorageKind Storage;

		choc::value::Value Value;

		Pin(UUID id, const char* name, PinType type, StorageKind storageKind = StorageKind::Value, choc::value::Value defaultValue = choc::value::Value()) :
			ID(id), NodeID(0), Name(name), Type(type), Kind(PinKind::Input), Storage(storageKind), Value(std::move(defaultValue))
		{}
	};

	struct Node
	{
		UUID ID;
		std::string Category, Name;
		std::vector<Pin> Inputs;
		std::vector<Pin> Outputs;
		ImColor Color;
		NodeType Type;
		ImVec2 Size;

		std::string State;
		std::string SavedState;

		Node(const UUID& id, const char* name, ImColor color = ImColor(255, 255, 255)) :
			ID(id), Name(name), Color(color), Type(NodeType::Blueprint), Size(0, 0)
		{}

		bool operator==(const Node& other) const
		{
			return ID == other.ID
				&& Category == other.Category
				&& Name == other.Name;
		}
	};

	struct Link
	{
		UUID ID;

		UUID StartPinID;
		UUID EndPinID;

		ImColor Color;

		Link(const UUID& id, const UUID& startPinId, const UUID& endPinId) :
			ID(id), StartPinID(startPinId), EndPinID(endPinId), Color(255, 255, 255)
		{
		}
	};


	//=================================================================
	/// Node factories

	namespace Nodes
	{
		using Registry = std::map<std::string, std::map<std::string, std::function<Node* ()>>>;
		
		class AbstractFactory
		{
		public:
			virtual ~AbstractFactory() = default;

			virtual Node* SpawnNode(const std::string& category, const std::string& type) = 0;
		};

		template<class T>
		class Factory : public AbstractFactory
		{
		public:
			static const Registry Registry;

			template<class T>
			[[nodiscard]] static Node* SpawnNodeStatic(const std::string& category, const std::string& type) 
			{
				return T::SpawnNodeStatic();
			};
		};

		//! Create your own Factory subclass if you need a different selection of nodes for your custom graph
		//! Create and register custom node spawn functions in .cpp file
		class DemoFactory : public Factory<DemoFactory>
		{
			[[nodiscard]] static Node* SpawnNodeStatic(const std::string& category, const std::string& type);

			[[nodiscard]] Node* SpawnNode(const std::string& category, const std::string& type) override { return SpawnNodeStatic(category, type); }
		};

		class SoundGraphNodeFactory : public Factory<SoundGraphNodeFactory>
		{
		public:
			[[nodiscard]] static Node* SpawnNodeStatic(const std::string& category, const std::string& type);

			[[nodiscard]] Node* SpawnNode(const std::string& category, const std::string& type) override { return SpawnNodeStatic(category, type); }

			using ProcessorInitArguments = std::map<std::string, std::map<std::string, const char*>>;
			static const ProcessorInitArguments ProcessorArguments;
		};
	}
}
