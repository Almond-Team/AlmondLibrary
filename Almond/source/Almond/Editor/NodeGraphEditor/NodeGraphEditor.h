#pragma once

#include "Almond/Editor/AssetEditorPanel.h"

#include "Nodes.h"

namespace ax::NodeEditor
{
	struct Style;
	struct EditorContext;

	namespace Utilities
	{
<<<<<<< HEAD
		struct BlueprintNodeBuilder; // TODO: rename it and rewrite it to use Almond::Texture2D
=======
		struct BlueprintNodeBuilder; // TODO: rename it and rewrite it to use Hazel::Texture2D
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	}
}

namespace Almond
{
	class NodeEditorModel;

	class NodeGraphEditorBase : public AssetEditor
	{
	public:
		NodeGraphEditorBase();
		virtual ~NodeGraphEditorBase() = default;

		// If you override this, make sure to call base class method from subclass.
		virtual void SetAsset(const Ref<Asset>& asset);
		Ref<Asset> GetAsset() { return m_GraphAsset; }

		virtual void OnUpdate(Timestep ts) override {}
		virtual void OnEvent(Event& e) override {}
	private:
		bool InitializeEditor();
		
		void Render() override final;

		// Called after drawing main Canvas
		virtual void OnRender() {};
		// Called before ending "Canvas" window
		virtual void OnRenderOnCanvas(ImVec2 min, ImVec2 max) {};

		virtual void DrawPinIcon(const Pin& pin, bool connected, int alpha);
		virtual void DrawNodes();

		virtual void DrawNodeContextMenu(Node* node);
		virtual void DrawPinContextMenu(Pin* pin);
		virtual void DrawLinkContextMenu(Link* link);

		virtual NodeEditorModel* GetModel() = 0;
		virtual const char* GetIconForSimpleNode(const std::string& simpleNodeIdentifier) const { return nullptr; }
	
	protected:
		// If you override this, make sure to call base class method from subclass.
		void OnClose() override;

		virtual void InitializeEditorStyle(ax::NodeEditor::Style* style );
		virtual int GetPinIconSize() { return 24; }

		bool IsPinAcceptingLink(const Pin& pin) { return m_AcceptingLinkPins.first == &pin || m_AcceptingLinkPins.second == &pin; }

		ImGuiWindowClass* GetWindowClass() { return &m_WindowClass; }
		void EnsureWindowIsDocked(ImGuiWindow* childWindow);

	protected:
		ax::NodeEditor::EditorContext* m_Editor = nullptr;
		bool m_Initialized = false;

		Ref<Asset> m_GraphAsset = nullptr;

		// If subclass graph editor has any custom nodes,
		// the popup UI items for them can be added on this callback
		std::function<Node* (bool searching, std::string_view searchedString)> onNodeListPopup = nullptr;

		// A pair of nodes that are accepting a link connection in this frame
		std::pair<Pin*, Pin*> m_AcceptingLinkPins{ nullptr, nullptr };

		// Render local states
		struct ContextState;
		std::unique_ptr<ContextState> m_State = nullptr;

		// For debugging
		bool m_ShowNodeIDs = false;
	
	private:
		ImGuiWindowClass m_WindowClass;
		ImGuiID m_MainDockID;
		std::unordered_map<ImGuiID, ImGuiID> m_DockIDs;

		std::string m_GraphStatePath;
	};


	//==================================================================================
	/// Demo Node Editor
	class DemoNodeEditorModel;

	class DemoNodeGraphEditor final : public NodeGraphEditorBase
	{
	public:
		DemoNodeGraphEditor();
		~DemoNodeGraphEditor();

		virtual void SetAsset(const Ref<Asset>& asset) override;

	private:
		ImGuiWindowFlags GetWindowFlags() override;
		void OnRender() override;

		const char* GetIconForSimpleNode(const std::string& simpleNodeIdentifier) const override;

		void DrawToolbar();
		void DrawDetailsPanel();

		NodeEditorModel* GetModel() override;

	private:
		std::unique_ptr<DemoNodeEditorModel> m_Model = nullptr;
	};

<<<<<<< HEAD
}
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5


