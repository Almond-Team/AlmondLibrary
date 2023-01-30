#include <alpch.h>
#include "Nodes.h"

#include "choc/text/choc_StringUtilities.h"

#define NODE_CATEGORY(name) std::string { #name }
#define DECLARE_NODE(category, name) {#name, category::name}
#define DECLARE_ARGS(name, args) {#name, args}

namespace Almond::Nodes
{
	//==========================================================================
	/// Base Nodes
	class Base
	{
	public:
		static Node* Input_Action()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(255, 128, 128));
			node->Category = "Base";

			node->Outputs.emplace_back(0, "Play", PinType::Function);
			node->Outputs.emplace_back(0, "Stop", PinType::Function);

			return node;
		}

		static Node* Output_Audio()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(255, 128, 128));
			node->Category = "Base";

			node->Inputs.emplace_back(0, "Left", PinType::Audio);
			node->Inputs.emplace_back(0, "Right", PinType::Audio);

			return node;
		}

		static Node* On_Finished()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(255, 128, 128));
			node->Category = "Base";

			node->Inputs.emplace_back(0, "On Finished", PinType::Function);

			return node;
		}

		static Node* Wave_Player()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(54, 207, 145));
			node->Category = "Base";

			node->Inputs.emplace_back(0, "Play", PinType::Function);
			node->Inputs.emplace_back(0, "Stop", PinType::Function);
			node->Inputs.emplace_back(0, "Wave Asset", PinType::Object);
			node->Inputs.emplace_back(0, "Start Time", PinType::Float, StorageKind::Value, choc::value::createFloat32(0.0f));
			node->Inputs.emplace_back(0, "Loop", PinType::Bool, StorageKind::Value, choc::value::createBool(false));
			node->Inputs.emplace_back(0, "Number of Loops", PinType::Int, StorageKind::Value, choc::value::createFloat32(-1.0f));

			node->Outputs.emplace_back(0, "On Play", PinType::Function);
			node->Outputs.emplace_back(0, "On Finish", PinType::Function);
			node->Outputs.emplace_back(0, "On Looped", PinType::Function);
			node->Outputs.emplace_back(0, "Playback Position", PinType::Float);
			node->Outputs.emplace_back(0, "Out Left", PinType::Audio);
			node->Outputs.emplace_back(0, "Out Right", PinType::Audio);

			return node;
		}

		static Node* LessThan()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(128, 195, 248));
			node->Category = "Base";

			node->Type = NodeType::Simple;
			node->Inputs.emplace_back(0, "Left", PinType::Float, StorageKind::Value, choc::value::createFloat32(0.0f));
			node->Inputs.emplace_back(0, "Right", PinType::Float, StorageKind::Value, choc::value::createFloat32(0.0f));
			node->Outputs.emplace_back(0, "Result", PinType::Float);

			return node;
		}
	};

	//==========================================================================
	// Math Nodes
	class Math
	{
	public:
		//static Node* Add()
		//{
		//	const std::string nodeName = choc::text::replace(__func__, "_", " ");

		//	auto* node = new Node();
		//	return node;
		//}

		//static Node* Subtract()
		//{
		//	const std::string nodeName = choc::text::replace(__func__, "_", " ");

		//	auto* node = new Node();
		//	return node;
		//}

		// TODO: if any of the audio inputs is not connected, fail to compile
		static Node* Multiply_Audio_Float()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(128, 195, 248));
			node->Category = "Math";

			node->Type = NodeType::Simple;
			node->Inputs.emplace_back(0, "Value", PinType::Audio, StorageKind::Value);
			node->Inputs.emplace_back(0, "Multiplier", PinType::Float, StorageKind::Value, choc::value::createFloat32(1.0f));
			node->Outputs.emplace_back(0, "Out", PinType::Audio);

			return node;
		}

		// TODO: if any of the audio inputs is not connected, fail to compile
		static Node* Multiply_Audio_Audio()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(128, 195, 248));
			node->Category = "Math";

			node->Type = NodeType::Simple;
			node->Inputs.emplace_back(0, "Value", PinType::Audio, StorageKind::Value);
			node->Inputs.emplace_back(0, "Multiplier", PinType::Audio, StorageKind::Value);
			node->Outputs.emplace_back(0, "Out", PinType::Audio);

			return node;
		}

		static Node* Add_Floats()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(128, 195, 248));
			node->Category = "Math";

			node->Type = NodeType::Simple;
			node->Inputs.emplace_back(0, "Value1", PinType::Float, StorageKind::Value, choc::value::createFloat32(1.0f));
			node->Inputs.emplace_back(0, "Value2", PinType::Float, StorageKind::Value, choc::value::createFloat32(1.0f));
			node->Outputs.emplace_back(0, "Out", PinType::Float);

			return node;
		}

		static Node* Increment_Int()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(128, 195, 248));
			node->Category = "Math";

			node->Type = NodeType::Blueprint;
			node->Inputs.emplace_back(0, "Trigger", PinType::Function);
			node->Inputs.emplace_back(0, "Reset", PinType::Function);
			node->Inputs.emplace_back(0, "In", PinType::Int, StorageKind::Value, choc::value::createInt32(0));
			node->Outputs.emplace_back(0, "On Trigger", PinType::Function);
			node->Outputs.emplace_back(0, "Out", PinType::Int);

			return node;
		}
	};


	//==========================================================================
	/// Array Nodes
	class Array
	{
	public:
		static Node* Get_Float()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(147, 226, 74));
			node->Category = "Array";

			node->Inputs.emplace_back(0, "Trigger", PinType::Function, StorageKind::Value);
			node->Inputs.emplace_back(0, "In Array", PinType::Float, StorageKind::Array);
			node->Inputs.emplace_back(0, "Index", PinType::Int, StorageKind::Value, choc::value::createInt32(0));
			node->Outputs.emplace_back(0, "Element", PinType::Float);

			return node;
		}

		static Node* Get_String()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(194, 75, 227));
			node->Category = "Array";

			node->Inputs.emplace_back(0, "Trigger", PinType::Function, StorageKind::Value);
			node->Inputs.emplace_back(0, "In Array", PinType::String, StorageKind::Array);
			node->Inputs.emplace_back(0, "Index", PinType::Int, StorageKind::Value, choc::value::createInt32(0));
			node->Outputs.emplace_back(0, "On Trigger", PinType::Function);
			node->Outputs.emplace_back(0, "Element", PinType::String);

			return node;
		}

		static Node* Get_Random_Float()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(147, 226, 74));
			node->Category = "Array";

			node->Inputs.emplace_back(0, "Next", PinType::Function, StorageKind::Value);
			node->Inputs.emplace_back(0, "In Array", PinType::Float, StorageKind::Array);
			node->Inputs.emplace_back(0, "Seed", PinType::Int, StorageKind::Value, choc::value::createInt32(-1));
			node->Outputs.emplace_back(0, "On Next", PinType::Function);
			node->Outputs.emplace_back(0, "Element", PinType::Float);

			return node;
		}

		static Node* Get_Random_Int()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(147, 226, 74));
			node->Category = "Array";

			node->Inputs.emplace_back(0, "Next", PinType::Function, StorageKind::Value);
			node->Inputs.emplace_back(0, "In Array", PinType::Int, StorageKind::Array);
			node->Inputs.emplace_back(0, "Seed", PinType::Int, StorageKind::Value, choc::value::createInt32(-1));
			node->Outputs.emplace_back(0, "On Next", PinType::Function);
			node->Outputs.emplace_back(0, "Element", PinType::Int);

			return node;
		}

		static Node* Get_Random_String()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), ImColor(194, 75, 227));
			node->Category = "Array";

			node->Inputs.emplace_back(0, "Next", PinType::Function, StorageKind::Value);
			node->Inputs.emplace_back(0, "In Array", PinType::String, StorageKind::Array);
			node->Inputs.emplace_back(0, "Seed", PinType::Int, StorageKind::Value, choc::value::createInt32(-1));
			node->Outputs.emplace_back(0, "On Next", PinType::Function);
			node->Outputs.emplace_back(0, "Element", PinType::String);

			return node;
		}

		static Node* Get_Random_Wave()
		{
			const std::string nodeName = choc::text::replace(__func__, "_", " ");

			auto* node = new Node(0, nodeName.c_str(), GetIconColor(PinType::Object));
			node->Category = "Array";

			node->Inputs.emplace_back(0, "Next", PinType::Function, StorageKind::Value);
			node->Inputs.emplace_back(0, "In Array", PinType::Object, StorageKind::Array);
			node->Inputs.emplace_back(0, "Seed", PinType::Int, StorageKind::Value, choc::value::createInt32(-1));
			node->Outputs.emplace_back(0, "On Next", PinType::Function);
			node->Outputs.emplace_back(0, "Element", PinType::Object);

			return node;
		}
	};

	Node* SoundGraphNodeFactory::SpawnNodeStatic(const std::string& category, const std::string& type)
	{
		if (const auto cat = Registry.find(category); cat != Registry.end())
		{
			if (const auto nodes = cat->second.find(type); nodes != cat->second.end())
			{
				return nodes->second();
			}

			AL_CORE_ERROR("SpawnNodeStatic() - Category {0} does not contain node type {1}", category, type);
			return nullptr;
		}

		AL_CORE_ERROR("SpawnNodeStatic() - Category {0} does not exist", category);
		return nullptr;
	}

	const std::map<std::string, std::map<std::string, std::function<Node* ()>>> SoundGraphNodeFactory::Registry =
	{
				{ NODE_CATEGORY(Base), {
											DECLARE_NODE(Base, Input_Action),
											DECLARE_NODE(Base, Output_Audio),
											DECLARE_NODE(Base, On_Finished),
											DECLARE_NODE(Base, Wave_Player),
											//DECLARE_NODE(Base, LessThan)
										}},
				{ NODE_CATEGORY(Math), {
											//DECLARE_NODE(Math, Add),
											//DECLARE_NODE(Math, Subtract),
											DECLARE_NODE(Math, Multiply_Audio_Float),
											DECLARE_NODE(Math, Multiply_Audio_Audio),
											DECLARE_NODE(Math, Add_Floats),
											DECLARE_NODE(Math, Increment_Int)
										}},
				{ NODE_CATEGORY(Array), {
											DECLARE_NODE(Array, Get_Float),
											//DECLARE_NODE(Array, Get_String),
											DECLARE_NODE(Array, Get_Random_Float),
											DECLARE_NODE(Array, Get_Random_Int),
											//DECLARE_NODE(Array, Get_Random_String),
											DECLARE_NODE(Array, Get_Random_Wave)
										}}
	};

	// TODO: maybe repurpose this for something else?
	const std::map<std::string, std::map<std::string, const char*>> SoundGraphNodeFactory::ProcessorArguments =
	{
				{ NODE_CATEGORY(Base), {
											//DECLARE_ARGS(Input_Action, ""),
											//DECLARE_ARGS(Output_Audio, ""),
											DECLARE_ARGS(Wave_Player, "(CONST_StartTime, CONST_NumberofLoops, CONST_Loop, CONST_WaveAsset)")
											//DECLARE_ARGS(LessThan, ""),
											//DECLARE_NODE(Basic, Input),
											//DECLARE_NODE(Basic, Output)
										}},
				{ NODE_CATEGORY(Math), {
											//DECLARE_ARGS(Math, Add),
											//DECLARE_ARGS(Math, Subtract),
											DECLARE_ARGS(Multiply_Audio_Float, "(CONST_FloatIn)"),
											DECLARE_ARGS(Increment_Int, "(CONST_In)")
										}},
				{ NODE_CATEGORY(Array), {
											DECLARE_ARGS(Get_Float, "(CONST_Type, CONST_Array, CONST_Index)"),
											DECLARE_ARGS(Get_String, "(CONST_Type, CONST_Array, CONST_Index)"),
											DECLARE_ARGS(Get_Random_Float, "(CONST_Type, CONST_ArrayType, CONST_ArraySize)"),
											DECLARE_ARGS(Get_Random_Int, "(CONST_Type, CONST_ArrayType, CONST_ArraySize)"),
											DECLARE_ARGS(Get_Random_String, "(CONST_Type, CONST_ArrayType, CONST_ArraySize)"),
											DECLARE_ARGS(Get_Random_Wave, "(CONST_Type, CONST_ArrayType, CONST_ArraySize)")
										}}
				/*{NODE_CATEGORY(Utility), {
											DECLARE_ARGS(Comment, ""),
											DECLARE_ARGS(Message, "")
										}}*/
	};
}
