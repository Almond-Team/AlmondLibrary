#pragma once

#include "Almond/Editor/NodeGraphEditor/NodeGraphEditor.h"
#include "SoundGraphNodeEditorModel.h"
#include "imgui-node-editor/imgui_node_editor.h"
#include "Almond/Editor/NodeGraphEditor/SoundGraph/SoundGraphEditorTypes.h"

namespace Almond
{
	namespace ed = ax::NodeEditor;
	namespace utils = ax::NodeEditor::Utilities;

	//==================================================================================
	/// SoundGraph Node Editor
	class SoundGraphNodeEditorModel;

	class SoundGraphNodeGraphEditor final : public NodeGraphEditorBase
	{
	public:
		SoundGraphNodeGraphEditor();
		~SoundGraphNodeGraphEditor();

		void SetAsset(const Ref<Asset>& asset) override;

		static ImColor GetTypeColour(const choc::value::Value& v);
		static std::pair<Nodes::SGTypes::ESGPinType, StorageKind> GetPinTypeAndStorageKindForValue(const choc::value::Value& v);

	private:
		ImGuiWindowFlags GetWindowFlags() override;
		void OnWindowStylePush() override;
		void OnWindowStylePop() override;

		void OnUpdate(Timestep ts) override;
		void OnRender() override;
		void OnRenderOnCanvas(ImVec2 min, ImVec2 max) override;

		void OnClose() override;

		const char* GetIconForSimpleNode(const std::string& simpleNodeIdentifier) const override;
		void DrawPinIcon(const Pin* pin, bool connected, int alpha) override;

		bool DrawPinPropertyEdit(PinPropertyContext& context) override;


		void DrawToolbar();
		void DrawDetailsPanel();

		void DrawNodeDetails(const UUID& nodeID);
		void DrawPropertyDetails(uint8_t propertyType, std::string_view propertyName);
		void DrawGraphIO();

		NodeEditorModel* GetModel() override;
		const NodeEditorModel* GetModel() const override;

	private:
		std::unique_ptr<SoundGraphNodeEditorModel> m_Model = nullptr;

		struct SelectedItem
		{
			enum EType
			{
				Invalid = 0, Input, Output, LocalVariable, Node
			};
			EType Type{ Invalid };

			std::string Name;
			UUID NodeID = 0;

			operator bool() const
			{
				return (!Name.empty() || NodeID) && Type != Invalid;
			}

			bool IsSelected(ESoundGraphPropertyType type, std::string_view name) const { return Type == FromPropertyType(type) && Name == name; }
			bool IsSelected(EType type, std::string_view name) const { return Type == type && Name == name; }

			void Select(ESoundGraphPropertyType type, std::string_view name) { Type = FromPropertyType(type); Name = name; NodeID = 0; ed::ClearSelection(); }
			/** Select property type */
			void Select(EType type, std::string_view name) { Type = type; Name = name; NodeID = 0; ed::ClearSelection(); }
			/** Select node */
			void Select(EType type, const UUID& nodeID) { Type = type; NodeID = nodeID; Name.clear(); }

			void Clear() { Type = Invalid; Name.clear(); NodeID = 0; }

			ESoundGraphPropertyType GetPropertyType() const
			{
				switch (Type)
				{
					case SelectedItem::Input: return ESoundGraphPropertyType::Input;
					case SelectedItem::Output: return ESoundGraphPropertyType::Output;
					case SelectedItem::LocalVariable: return ESoundGraphPropertyType::LocalVariable;
					case SelectedItem::Node:
					case SelectedItem::Invalid:
					default: return ESoundGraphPropertyType::Invalid;
				}
			}

			EType FromPropertyType(ESoundGraphPropertyType type) const
			{
				switch (type)
				{
					case ESoundGraphPropertyType::Input: return SelectedItem::Input;
					case ESoundGraphPropertyType::Output: return SelectedItem::Output;
					case ESoundGraphPropertyType::LocalVariable: return SelectedItem::LocalVariable;
					case ESoundGraphPropertyType::Invalid:
					default: return SelectedItem::Invalid;
				}
			}
		};
		Scope<SelectedItem> m_SelectedItem = nullptr;
	};
}
