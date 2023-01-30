#include "alpch.h"
#include "NodeGraphEditor.h"

#include <ranges>

#include "Almond/Asset/AssetManager.h"
#include "NodeGraphAsset.h"
#include "NodeEditorModel.h"
#include "imgui-node-editor/imgui_node_editor.h"
#include "imgui-node-editor/imgui_node_editor_internal.h"

#include "imgui-node-editor/builders.h"
#include "Almond/Vendor/imgui-node-editor/widgets.h"

#include "Almond/ImGui/ImGuiUtilities.h"
#include "Almond/ImGui/Colors.h"
#include "Almond/Core/Input.h"

#include "Almond/Editor/EditorResources.h"

#include "choc/text/choc_StringUtilities.h"
#include "choc/text/choc_FloatToString.h"

namespace ed = ax::NodeEditor;
namespace utils = ax::NodeEditor::Utilities;

static ax::NodeEditor::Detail::EditorContext* GetEditorContext()
{
	return reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor());
}

namespace Almond
{
	void NodeGraphEditorBase::InitializeEditorStyle(ax::NodeEditor::Style* style)
	{
		// Style
		auto& editorStyle = ed::GetStyle();
		editorStyle.NodePadding = { 0.0f, 4.0f, 0.0f, 0.0f }; // This mostly affects Comment nodes
		editorStyle.NodeRounding = 3.0f;
		editorStyle.NodeBorderWidth = 1.0f;
		editorStyle.HoveredNodeBorderWidth = 2.0f;
		editorStyle.SelectedNodeBorderWidth = 3.0f;
		editorStyle.PinRounding = 2.0f;
		editorStyle.PinBorderWidth = 0.0f;
		editorStyle.LinkStrength = 80.0f;
		editorStyle.ScrollDuration = 0.35f;
		editorStyle.FlowMarkerDistance = 30.0f;
		editorStyle.FlowDuration = 2.0f;
		editorStyle.GroupRounding = 0.0f;
		editorStyle.GroupBorderWidth = 0.0f;
		editorStyle.GridSnap = 8.0f;

		// Extra (for now just using defaults)
		editorStyle.PivotAlignment = ImVec2(0.5f, 0.5f);    // This one is changed in Draw
		editorStyle.PivotSize = ImVec2(0.0f, 0.0f);         // This one is changed in Draw
		editorStyle.PivotScale = ImVec2(1, 1);              // This one is not used
		editorStyle.PinCorners = ImDrawFlags_RoundCornersAll;
		editorStyle.PinRadius = 0.0f;       // This one is changed in Draw
		editorStyle.PinArrowSize = 0.0f;    // This one is changed in Draw
		editorStyle.PinArrowWidth = 0.0f;   // This one is changed in Draw

		// Colours
		editorStyle.Colors[ed::StyleColor_Bg] = ImColor(23, 24, 28, 200);
		editorStyle.Colors[ed::StyleColor_Grid] = ImColor(60, 60, 60, 40);
		editorStyle.Colors[ed::StyleColor_NodeBg] = ImColor(31, 33, 38, 255);
		editorStyle.Colors[ed::StyleColor_NodeBorder] = ImColor(51, 54, 62, 140);
		editorStyle.Colors[ed::StyleColor_HovNodeBorder] = ImColor(60, 180, 255, 150);
		editorStyle.Colors[ed::StyleColor_SelNodeBorder] = ImColor(255, 225, 135, 255);
		editorStyle.Colors[ed::StyleColor_NodeSelRect] = ImColor(5, 130, 255, 64);
		editorStyle.Colors[ed::StyleColor_NodeSelRectBorder] = ImColor(5, 130, 255, 128);
		editorStyle.Colors[ed::StyleColor_HovLinkBorder] = ImColor(60, 180, 255, 255);
		editorStyle.Colors[ed::StyleColor_SelLinkBorder] = ImColor(255, 225, 135, 255);
		editorStyle.Colors[ed::StyleColor_LinkSelRect] = ImColor(5, 130, 255, 64);
		editorStyle.Colors[ed::StyleColor_LinkSelRectBorder] = ImColor(5, 130, 255, 128);
		editorStyle.Colors[ed::StyleColor_PinRect] = ImColor(60, 180, 255, 0);
		editorStyle.Colors[ed::StyleColor_PinRectBorder] = ImColor(60, 180, 255, 0);
		editorStyle.Colors[ed::StyleColor_Flow] = ImColor(255, 128, 64, 255);
		editorStyle.Colors[ed::StyleColor_FlowMarker] = ImColor(255, 128, 64, 255);
		editorStyle.Colors[ed::StyleColor_GroupBg] = ImColor(255, 255, 255, 30);
		editorStyle.Colors[ed::StyleColor_GroupBorder] = ImColor(0, 0, 0, 0);
	}

	struct NodeGraphEditorBase::ContextState
	{
		bool CreateNewNode = false;
		Pin* NewNodeLinkPin = nullptr;
		Pin* NewLinkPin = nullptr;
		bool DraggingInputField = false;

		ed::NodeId ContextNodeId = 0;
		ed::LinkId ContextLinkId = 0;
		ed::PinId ContextPinId = 0;
	};

	NodeGraphEditorBase::NodeGraphEditorBase()
		: AssetEditor("Node Editor")
	{
		m_State = std::make_unique<ContextState>();
	}

	void NodeGraphEditorBase::OnClose()
	{
		GetModel()->SaveAll();

		if (m_Editor)
		{
			ed::DestroyEditor(m_Editor);
			m_Editor = nullptr;
		}

		m_GraphAsset = nullptr;
	}

	void NodeGraphEditorBase::SetAsset(const Ref<Asset>& asset)
	{
		m_GraphAsset = asset;
	}

	bool NodeGraphEditorBase::InitializeEditor()
	{
		if (!m_GraphAsset) return false;

		ed::Config config;
		config.SettingsFile = nullptr;
		config.UserPointer = this;

		// Save graph state
		config.SaveSettings = [](const char* data, size_t size, ed::SaveReasonFlags reason, void* userPointer) -> bool
		{
			auto* nodeEditor = static_cast<NodeGraphEditorBase*>(userPointer);
			return nodeEditor->GetModel()->SaveGraphState(data, size);
		};

		// Load graph state
		config.LoadSettings = [](char* data, void* userPointer) -> size_t
		{
			auto* nodeEditor = static_cast<NodeGraphEditorBase*>(userPointer);
			const std::string& graphState = nodeEditor->GetModel()->LoadGraphState();

			if (!data)
			{
				// return size
				return graphState.size();
			}
			else
			{
				// load data
				memcpy(data, graphState.data(), graphState.size());
			}
		};

		// Restore node location
		config.LoadNodeSettings = [](ed::NodeId nodeId, char* data, void* userPointer) -> size_t
		{
			auto* nodeEditor = static_cast<NodeGraphEditorBase*>(userPointer);

			if (!nodeEditor->GetModel()) return 0;

			const auto node = nodeEditor->GetModel()->FindNode(UUID(nodeId.Get()));
			if (!node) return 0;


			if (data != nullptr)
			{
				memcpy(data, node->State.data(), node->State.size());
			}
			return node->State.size();
		};

		// Store node location
		config.SaveNodeSettings = [](ed::NodeId nodeId, const char* data, size_t size, ed::SaveReasonFlags reason, void* userPointer) -> bool
		{
			auto* nodeEditor = static_cast<NodeGraphEditorBase*>(userPointer);

			if (!nodeEditor->GetModel()) return false;

			const auto node = nodeEditor->GetModel()->FindNode(UUID(nodeId.Get()));
			if (!node) return false;

			node->State.assign(data, size);

			////self->TouchNode(nodeId);

			return true;
		};

		m_Editor = ed::CreateEditor(&config);
		ed::SetCurrentEditor(m_Editor);

		InitializeEditorStyle(&ed::GetStyle());

		// Centre viewport around content of the graph
		ed::NavigateToContent();

		return true;
	}

	void NodeGraphEditorBase::DrawNodeContextMenu(Node* node)
	{
		ImGui::TextUnformatted("Node Context Menu");
		ImGui::Separator();
		if (node)
		{
			ImGui::Text("ID: %s", std::to_string(node->ID).c_str());
			ImGui::Text("Inputs: %d", static_cast<int>(node->Inputs.size()));
			ImGui::Text("Outputs: %d", static_cast<int>(node->Outputs.size()));
		}
		else
		{
			ImGui::Text("Unknown node: %p", m_State->ContextNodeId.AsPointer());
		}
		ImGui::Separator();
		if (ImGui::MenuItem("Delete"))
		{
			ed::DeleteNode(m_State->ContextNodeId);
		}
	}

	void NodeGraphEditorBase::DrawPinContextMenu(Pin* pin)
	{
		// TODO: move this to Utils header
		auto GetTypeName = [](const choc::value::Value& v) -> std::string
		{
			const bool isArray = v.isArray();
			const choc::value::Type type = isArray ? v.getType().getElementType() : v.getType();

			if (type.isFloat())  return "Float";
			if (type.isInt32())  return "Int";
			if (type.isBool())   return "Bool";
			if (type.isString()) return "String";
			if (type.isInt64())  return "AssetHandle"; //? might not be desireable in all cases to reserve int64 to AssetHandles
			if (type.isObject())
			{
				if (isArray && v[0].hasObjectMember("TypeName"))	return v[0]["TypeName"].get<std::string>();
				if (v.hasObjectMember("TypeName"))					return v["TypeName"].get<std::string>();
			}

			else return "invalid";
		};

		ImGui::TextUnformatted("Pin Context Menu");
		ImGui::Separator();
		if (pin)
		{
			ImGui::Text("ID: %s", std::to_string(pin->ID).c_str());
			if (pin->NodeID)
			{
				ImGui::Text("Node: %s", std::to_string(pin->NodeID).c_str());
			}
			else
			{
				ImGui::Text("Node: %s", "<none>");
			}

			ImGui::Text("Value type: %s", GetTypeName(pin->Value).c_str());
		}
		else
		{
			ImGui::Text("Unknown pin: %s", m_State->ContextPinId.AsPointer());
		}
	}

	void NodeGraphEditorBase::DrawLinkContextMenu(Link* link)
	{
		ImGui::TextUnformatted("Link Context Menu");
		ImGui::Separator();
		if (link)
		{
			ImGui::Text("ID: %s", std::to_string(link->ID).c_str());
			ImGui::Text("From: %s", std::to_string(link->StartPinID).c_str());
			ImGui::Text("To: %s", std::to_string(link->EndPinID).c_str());
		}
		else
		{
			ImGui::Text("Unknown link: %p", m_State->ContextLinkId.AsPointer());
		}
		ImGui::Separator();
		if (ImGui::MenuItem("Delete"))
		{
			ed::DeleteLink(m_State->ContextLinkId);
		}
	}

	static AssetHandle s_AssetComboSelectedHandle = 0;
	static Node* s_AssetComboNode = nullptr;
	static Pin* s_AssetComboPin = nullptr;
	static ImVec2 s_AssetComboStart;
	static ImVec2 s_AssetComboSize = ImVec2(0.0f, 280.0f);
	static bool s_ShouldAssetComboOpen = false;
	static const char* s_AssetComboPopupID = "AssetPinCombo";

	struct SelectAssetPinContext
	{
		UUID PinID = 0;
		AssetHandle SelectedAssetHandle = 0;
		std::string AssetType;
	};

	static SelectAssetPinContext s_SelectAssetContext;

	void NodeGraphEditorBase::Render()
	{
		if (!GetModel()) return;

		if (!m_Editor || !m_Initialized)
		{
			m_Initialized = InitializeEditor();
		}

		// Main Docking Space
		//-------------------
		ImGuiDockNodeFlags dockFlags = ImGuiDockNodeFlags_AutoHideTabBar;
		m_MainDockID = ImGui::DockSpace(ImGui::GetID("NodeEditor"), ImVec2(0, 0), dockFlags);

		UI::ScopedStyle stylePadding(ImGuiStyleVar_WindowPadding, ImVec2(2.0f, 2.0f));

		// TODO: this might have to be unique ID of the asset to prevend docking with other graph windows
		m_WindowClass.ClassId = ImGui::GetID("NodeEditor");
		m_WindowClass.DockingAllowUnclassed = false;

		ImGui::SetNextWindowDockID(m_MainDockID, ImGuiCond_Always);
		ImGui::SetNextWindowClass(GetWindowClass());

		ImGui::Begin("Canvas", nullptr, ImGuiWindowFlags_NoCollapse);

		// This ensures that we don't start selection rectangle when dragging Canvas window titlebar
		bool draggingnCanvasTitlebar = false;
		if (ImGui::IsItemActive())
		{
			draggingnCanvasTitlebar = true;
		}


		ed::SetCurrentEditor(m_Editor);

		ed::NodeId& contextNodeId = m_State->ContextNodeId;
		ed::LinkId& contextLinkId = m_State->ContextLinkId;
		ed::PinId& contextPinId = m_State->ContextPinId;
		auto& createNewNode = m_State->CreateNewNode;
		auto& newNodeLinkPin = m_State->NewNodeLinkPin;
		auto& newLinkPin = m_State->NewLinkPin;

		// Set to 'true' to prevent editor from creating selection rectangle
		// when draggin node input field
		auto& draggingInputField = m_State->DraggingInputField;

		static bool s_NewNodePopupOpening = false;

		ed::Begin("Node editor");
		{
			auto cursorTopLeft = ImGui::GetCursorScreenPos();

			DrawNodes();

			// Links
			for (auto& link : GetModel()->GetLinks())
			{
				ed::Link(ed::LinkId(link.ID), ed::PinId(link.StartPinID), ed::PinId(link.EndPinID), link.Color, 2.0f);
			}

			m_AcceptingLinkPins = { nullptr, nullptr };

			// Draw dragging Link
			if (!createNewNode)
			{
				if (ed::BeginCreate(ImColor(255, 255, 255), 2.0f))
				{
					auto showLabel = [](const char* label, ImColor color)
					{
						ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetTextLineHeight());
						const auto size = ImGui::CalcTextSize(label);

						const auto padding = ImGui::GetStyle().FramePadding;
						const auto spacing = ImGui::GetStyle().ItemSpacing;

						ImGui::SetCursorPos(ImGui::GetCursorPos() + ImVec2(spacing.x, -spacing.y));

						const auto rectMin = ImGui::GetCursorScreenPos() - padding;
						const auto rectMax = ImGui::GetCursorScreenPos() + size + padding;

						const auto drawList = ImGui::GetWindowDrawList();
						drawList->AddRectFilled(rectMin, rectMax, color, size.y * 0.15f);
						ImGui::TextUnformatted(label);
					};

					ed::PinId startPinId = 0, endPinId = 0;
					if (ed::QueryNewLink(&startPinId, &endPinId))
					{
						auto startPin = GetModel()->FindPin(startPinId.Get());
						auto endPin = GetModel()->FindPin(endPinId.Get());

						newLinkPin = startPin ? startPin : endPin;

						if (startPin->Kind == PinKind::Input)
						{
							std::swap(startPin, endPin);
							std::swap(startPinId, endPinId);
						}

						if (startPin && endPin)
						{
							if (NodeEditorModel::LinkQueryResult canConnect = GetModel()->CanCreateLink(startPin, endPin))
							{
								m_AcceptingLinkPins.first = startPin;
								m_AcceptingLinkPins.second = endPin;
								showLabel("+ Create Link", ImColor(32, 45, 32, 180));
								if (ed::AcceptNewItem(ImColor(128, 255, 128), 4.0f))
								{
									GetModel()->CreateLink(startPin, endPin);
								}
							}
							else
							{
								switch (canConnect.Reason)
								{
									case NodeEditorModel::LinkQueryResult::IncompatibleStorageKind:
									case NodeEditorModel::LinkQueryResult::IncompatiblePinKind:
									{
										showLabel("x Incompatible Pin Kind", ImColor(45, 32, 32, 180));
										ed::RejectNewItem(ImColor(255, 0, 0), 2.0f);
										break;
									}
									case NodeEditorModel::LinkQueryResult::IncompatibleType:
									{
										showLabel("x Incompatible Pin Type", ImColor(45, 32, 32, 180));
										ed::RejectNewItem(ImColor(255, 128, 128), 1.0f);
										break;
									}
									case NodeEditorModel::LinkQueryResult::SamePin:
									case NodeEditorModel::LinkQueryResult::SameNode:
									{
										showLabel("x Cannot connect to self", ImColor(45, 32, 32, 180));
										ed::RejectNewItem(ImColor(255, 0, 0), 1.0f);
										break;
									}
									case NodeEditorModel::LinkQueryResult::InvalidStartPin:
									case NodeEditorModel::LinkQueryResult::InvalidEndPin:
									default: break;
								}
							}
						}
					}

					ed::PinId pinId = 0;
					if (ed::QueryNewNode(&pinId))
					{
						newLinkPin = GetModel()->FindPin(pinId.Get());
						if (newLinkPin)
						{
							showLabel("+ Create Node", ImColor(32, 45, 32, 180));
						}

						/*if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
						{
							createNewNode = true;
							newNodeLinkPin = GetModel()->FindPin(pinId.Get());
							newLinkPin = nullptr;

							ed::Suspend();
							ImGui::OpenPopup("Create New Node");
							ed::Resume();
						}*/
						if (ed::AcceptNewItem())
						{
							createNewNode = true;
							newNodeLinkPin = GetModel()->FindPin(pinId.Get());
							newLinkPin = nullptr;

							ed::Suspend();
							ImGui::OpenPopup("Create New Node");
							s_NewNodePopupOpening = true;
							ed::Resume();
						}
					}
				}
				else
				{
					newLinkPin = nullptr;
				}

				ed::EndCreate();

				if (ed::BeginDelete())
				{
					ed::LinkId linkId = 0;
					while (ed::QueryDeletedLink(&linkId))
					{
						if (ed::AcceptDeletedItem())
						{
							GetModel()->RemoveLink(linkId.Get());
						}
					}

					ed::NodeId nodeId = 0;
					while (ed::QueryDeletedNode(&nodeId))
					{
						if (ed::AcceptDeletedItem())
						{
							GetModel()->RemoveNode(nodeId.Get());
						}
					}
				}
				ed::EndDelete();
			}

			ImGui::SetCursorScreenPos(cursorTopLeft);

			ed::Suspend();

			if (ed::ShowNodeContextMenu(&contextNodeId))
			{
				ImGui::OpenPopup("Node Context Menu");
			}
			else if (ed::ShowPinContextMenu(&contextPinId))
			{
				ImGui::OpenPopup("Pin Context Menu");
			}
			else if (ed::ShowLinkContextMenu(&contextLinkId))
			{
				ImGui::OpenPopup("Link Context Menu");
			}
			else if (ed::ShowBackgroundContextMenu())
			{
				ImGui::OpenPopup("Create New Node");
				s_NewNodePopupOpening = true;
				newNodeLinkPin = nullptr;
			}
			ed::Resume();
			ed::Suspend();

			UI::ScopedStyle windowPadding(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
			UI::ScopedStyle disableBorder(ImGuiStyleVar_FrameBorderSize, 0.0f);
			UI::ScopedColorStack popupColours(ImGuiCol_HeaderHovered, IM_COL32(0, 0, 0, 80),
											   ImGuiCol_Separator, IM_COL32(90, 90, 90, 255),
											   ImGuiCol_Text, Colors::Theme::textBrighter);

			if (UI::BeginPopup("Node Context Menu"))
			{
				auto node = GetModel()->FindNode(contextNodeId.Get());
				DrawNodeContextMenu(node);

				UI::EndPopup();
			}

			if (UI::BeginPopup("Pin Context Menu"))
			{
				auto pin = GetModel()->FindPin(contextPinId.Get());
				DrawPinContextMenu(pin);

				UI::EndPopup();
			}

			if (UI::BeginPopup("Link Context Menu"))
			{
				auto link = GetModel()->FindLink(contextLinkId.Get());
				DrawLinkContextMenu(link);

				UI::EndPopup();
			}

			if (UI::BeginPopup("Create New Node"))
			{
				auto newNodePosition = ed::ScreenToCanvas(ImGui::GetMousePosOnOpeningCurrentPopup());

				Node* node = nullptr;

				// Search widget
				static bool grabFocus = true;
				static std::string searchString;
				if (ImGui::GetCurrentWindow()->Appearing)
				{
					grabFocus = true;
					searchString.clear();
				}
				UI::ShiftCursorX(4.0f);
				UI::Widgets::SearchWidget(searchString, "Search nodes...", &grabFocus);

				{
					const bool searching = !searchString.empty();
					UI::ScopedColorStack headerColours(ImGuiCol_Header, IM_COL32(255, 255, 255, 0),
					                                    ImGuiCol_HeaderActive, IM_COL32(45, 46, 51, 255),
					                                    ImGuiCol_HeaderHovered, IM_COL32(0, 0, 0, 80));

					// If subclass graph editor has any custom nodes,
					// the popup items for them can be added here
					if (onNodeListPopup)
					{
						node = onNodeListPopup(searching, searchString);
					}

					const auto& nodeRegistry = GetModel()->GetNodeTypes();

					for (const auto& [categoryName, category] : nodeRegistry)
					{

						// Can use this instead of the collapsing header
						//UI::PopupMenuHeader(categoryName, true, false);

						if (searching)
						{
							ImGui::SetNextItemOpen(true);
						}

						ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(170, 170, 170, 255));
						if (ImGui::CollapsingHeader(categoryName.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
						{
							ImGui::PopStyleColor(); // header Text
							ImGui::Separator();

							ImGui::Indent();
							//-------------------------------------------------
							if (searching)
							{
								for (const auto& nodeName : category | std::views::keys)
								{
									const std::string nameNoUnderscores = choc::text::replace(nodeName, "_", " ");

									if (UI::IsMatchingSearch(categoryName, searchString) || UI::IsMatchingSearch(nodeName, searchString))
									{
										if (ImGui::MenuItem(nameNoUnderscores.c_str()))
										{
											node = GetModel()->CreateNode(categoryName, nodeName);
										}
									}
								}
							}
							else
							{
								for (const auto& nodeName : category | std::views::keys)
								{
									if (ImGui::MenuItem(choc::text::replace(nodeName, "_", " ").c_str()))
									{
										node = GetModel()->CreateNode(categoryName, nodeName);
									}
								}
							}

							if (nodeRegistry.contains(categoryName))
							{
								ImGui::Spacing();
							}
							ImGui::Unindent();
						}
						else
						{
							ImGui::PopStyleColor(); // header Text
						}
					}
				}

				if (node)
				{
					createNewNode = false;

					ed::SetNodePosition(ed::NodeId(node->ID), newNodePosition);

					if (auto startPin = newNodeLinkPin)
					{
						auto& pins = startPin->Kind == PinKind::Input ? node->Outputs : node->Inputs;

						for (auto& pin : pins)
						{
							if (GetModel()->CanCreateLink(startPin, &pin))
							{
								auto endPin = &pin;
								if (startPin->Kind == PinKind::Input)
								{
									std::swap(startPin, endPin);
								}

								GetModel()->CreateLink(startPin, endPin);

								break;
							}
						}
					}
				}
				auto* popupWindow = ImGui::GetCurrentWindow();
				auto shadowRect = ImRect(popupWindow->Pos, popupWindow->Pos + popupWindow->Size);

				s_NewNodePopupOpening = false;

				UI::EndPopup();
				UI::DrawShadow(EditorResources::ShadowTexture, 14.0f, shadowRect, 1.3f);

			}
			else
				createNewNode = false;

			ed::Resume();
		}

		//? This is a bit ugly, but works. Should be changed later and moved to DrawNodes()
		if (s_AssetComboPin != nullptr)
		{
			ed::Suspend();

			if (s_ShouldAssetComboOpen && !ImGui::IsPopupOpen(s_AssetComboPopupID))
			{
				ImGuiIO& io = ImGui::GetIO();
				io.MousePosPrev = io.MousePos;
				io.MousePos = s_AssetComboStart;
				ImGui::OpenPopup(s_AssetComboPopupID);
				io.MousePos = io.MousePosPrev;

				s_ShouldAssetComboOpen = false;
			}

			Ref<AudioFile> asset;
			if (UI::PropertyAssetDropdown(s_AssetComboPopupID, asset, s_AssetComboSize, &s_AssetComboSelectedHandle))
			{
				AL_CORE_INFO("Asset selected");
				/*choc::value::Value customValueType = choc::value::createObject("AssetHandle",
																			   "TypeName", "AssetHandle",
																			   "Value", std::to_string((uint64_t)s_AssetComboSelectedHandle));*/
				s_AssetComboPin->Value = choc::value::Value(static_cast<int64_t>(s_AssetComboSelectedHandle));

				if (GetModel()->onPinValueChanged)
				{
					GetModel()->onPinValueChanged(s_AssetComboNode->ID, s_AssetComboPin->ID);
				}

				s_AssetComboNode = nullptr;
				s_AssetComboPin = nullptr;
				s_AssetComboSelectedHandle = 0;
				ImGui::CloseCurrentPopup();
			}

			ed::Resume();
		}

		ed::End();
		auto editorMin = ImGui::GetItemRectMin();
		auto editorMax = ImGui::GetItemRectMax();

		// Draw current zoom level
		{
			UI::ScopedFont largeFont(ImGui::GetIO().Fonts->Fonts[1]);
			const ImVec2 zoomLabelPos({ editorMin.x + 20.0f, editorMax.y - 40.0f });
			const std::string zoomLabelText = "Zoom " + choc::text::floatToString(ed::GetCurrentZoom(), 1, true);

			ImGui::GetWindowDrawList()->AddText(zoomLabelPos, IM_COL32(255, 255, 255, 60), zoomLabelText.c_str());
		}

		UI::DrawShadowInner(EditorResources::ShadowTexture, 50.0f, editorMin, editorMax, 0.3f, (editorMax.y - editorMin.y) / 4.0f);

		// A big of a hack to prevent editor from dragging and selecting while dragging an input field
		// It still draws a dot where the Selection Action should be, but it's not too bad
		if (draggingInputField || draggingnCanvasTitlebar)
		{
			auto* editor = GetEditorContext();
			if (auto* action = editor->GetCurrentAction())
			{
				if (auto* dragAction = action->AsDrag())
				{
					dragAction->m_Clear = true;
				}
				if (auto* selectAction = action->AsSelect())
				{
					selectAction->m_IsActive = false;
				}
			}
		}

		// Draw on top of canvas for subclasses
		OnRenderOnCanvas(editorMin, editorMax);

		ImGui::End(); // Canvas

		// Draw windows of subclasses
		OnRender();
	}

	void NodeGraphEditorBase::EnsureWindowIsDocked(ImGuiWindow* childWindow)
	{
		if (childWindow->DockNode && childWindow->DockNode->ParentNode)
		{
			m_DockIDs[childWindow->ID] = childWindow->DockNode->ParentNode->ID;
		}

		//? For some reason IsAnyMouseDown is not reporting correctly anymore
		//? So for now "auto docking" is disabled
		if (!childWindow->DockIsActive && !ImGui::IsAnyMouseDown() && !childWindow->DockNode && !childWindow->DockNodeIsVisible)
		{
			if (!m_DockIDs[childWindow->ID])
			{
				m_DockIDs[childWindow->ID] = m_MainDockID;
			}

			ImGui::SetWindowDock(childWindow, m_DockIDs[childWindow->ID], ImGuiCond_Always);
		}
	}

	//static ed::PinId s_CurrentComboPinID;

	void NodeGraphEditorBase::DrawNodes()
	{
		utils::BlueprintNodeBuilder builder(UI::GetTextureID(EditorResources::TranslucencyTexture), EditorResources::TranslucencyTexture->GetWidth(), EditorResources::TranslucencyTexture->GetHeight());

		auto drawItemActivityOutline = [](float rounding = 0.0f)
		{
			auto* drawList = ImGui::GetWindowDrawList();
			if (ImGui::IsItemHovered() && !ImGui::IsItemActive())
			{
				drawList->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
					ImColor(60, 60, 60), rounding, 0, 1.5f);
			}
			if (ImGui::IsItemActive())
			{
				drawList->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
					ImColor(50, 50, 50), rounding, 0, 1.0f);
			}
		};

		bool openAssetPopup = false;

		//=============================================================
		/// Basic nodes
		for (auto& node : GetModel()->GetNodes())
		{
			if (node.Type != NodeType::Blueprint && node.Type != NodeType::Simple) continue;

			const auto isSimple = node.Type == NodeType::Simple;

			bool hasOutputDelegates = false;
			for (auto& output : node.Outputs)
			{
				if (output.Type == PinType::Delegate)
				{
					hasOutputDelegates = true;
				}
			}

			builder.Begin(ed::NodeId(node.ID));
			if (!isSimple)
			{

				builder.Header(node.Color);
				{
					ImGui::Spring(0);
					UI::ScopedColor headerTextColour(ImGuiCol_Text, IM_COL32(210, 210, 210, 255));

					ImGui::TextUnformatted(node.Name.c_str());

					if (m_ShowNodeIDs)
					{
						ImGui::TextUnformatted(("(" + std::to_string(node.ID) + ")").c_str());
					}
				}
				ImGui::Spring(1);

				constexpr float nodeHeaderHeight = 18.0f;
				ImGui::Dummy(ImVec2(0, nodeHeaderHeight));
				if (hasOutputDelegates)
				{
					ImGui::BeginVertical("delegates", ImVec2(0, nodeHeaderHeight));
					ImGui::Spring(1, 0);
					for (auto& output : node.Outputs)
					{
						if (output.Type != PinType::Delegate) continue;

						auto alpha = ImGui::GetStyle().Alpha;
						if (m_State->NewLinkPin && !GetModel()->CanCreateLink(m_State->NewLinkPin, &output) && &output != m_State->NewLinkPin)
						{
							alpha = alpha * (48.0f / 255.0f);
						}

						ed::BeginPin(ed::PinId(output.ID), ed::PinKind::Output);
						ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
						ed::PinPivotSize(ImVec2(0, 0));
						ImGui::BeginHorizontal(output.ID);
						UI::ScopedStyle alphaStyle(ImGuiStyleVar_Alpha, alpha);
						if (!output.Name.empty())
						{
							ImGui::TextUnformatted(output.Name.c_str());
							ImGui::Spring(0);
						}
						DrawPinIcon(output, GetModel()->IsPinLinked(output.ID), static_cast<int>(alpha * 255));
						ImGui::Spring(0, ImGui::GetStyle().ItemSpacing.x / 2);
						ImGui::EndHorizontal();
						ed::EndPin();
					}
					ImGui::Spring(1, 0);
					ImGui::EndVertical();
					ImGui::Spring(0, ImGui::GetStyle().ItemSpacing.x / 2);
				}
				else
				{
					ImGui::Spring(0);
				}
				builder.EndHeader();

			}

			for (auto& input : node.Inputs)
			{
				bool pinValueChanged = false;

				auto alpha = ImGui::GetStyle().Alpha;
				if (m_State->NewLinkPin && !GetModel()->CanCreateLink(m_State->NewLinkPin, &input) && &input != m_State->NewLinkPin)
				{
					alpha = alpha * (48.0f / 255.0f);
				}

				builder.Input(ed::PinId(input.ID));
				UI::ScopedStyle alphaStyle(ImGuiStyleVar_Alpha, alpha);
				DrawPinIcon(input, GetModel()->IsPinLinked(input.ID), static_cast<int>(alpha * 255));
				ImGui::Spring(0);

				// Draw input pin name
				if (!isSimple && !input.Name.empty())
				{
					ImGui::TextUnformatted(input.Name.c_str());
					ImGui::Spring(0);
				}

				// Need to disable editor shortcuts and drag-selecting while editing or dragging input field
				auto deactivateInputIfDragging = [&](bool& wasActive)
				{
					if (ImGui::IsItemActive() && !wasActive)
					{
						m_State->DraggingInputField = true;
						ed::EnableShortcuts(false);
						wasActive = true;
					}
					else if (!ImGui::IsItemActive() && wasActive)
					{
						m_State->DraggingInputField = false;
						ed::EnableShortcuts(true);
						wasActive = false;
					}
				};

				// Draw input fields for non-array pins
				if (input.Type == PinType::Bool && input.Storage != StorageKind::Array)
				{
					// Draw input field if the pin is not linked
					if (!GetModel()->IsPinLinked(input.ID))
					{
						static bool wasActive = false;

						UI::ScopedStyle frameRounding(ImGuiStyleVar_FrameRounding, 2.5f);
						bool pinValue = !input.Value.isVoid() ? input.Value.get<bool>() : false;
						if (ImGui::Checkbox("##bool", &pinValue))
						{
							input.Value = choc::value::createBool(pinValue);
							pinValueChanged = true;
						}

						drawItemActivityOutline(2.5f);
						deactivateInputIfDragging(wasActive);

						ImGui::Spring(0);
					}
				}
				if ((input.Storage != StorageKind::Array) && (input.Type == PinType::Float
					|| input.Type == PinType::Int
					|| input.Type == PinType::String))
				{
					// Draw input field if the pin is not linked
					if (!GetModel()->IsPinLinked(input.ID))
					{
						UI::ScopedStyle frameRounding(ImGuiStyleVar_FrameRounding, 2.5f);

						if (input.Type == PinType::Float)
						{
							static bool wasActive = false;

							ImGui::PushItemWidth(40.0f);
							float pinValue = !input.Value.isVoid() ? input.Value.get<float>() : 0.0f;
							if (ImGui::DragFloat("##floatIn", &pinValue, 0.01f, 0.0f, 0.0f, "%.2f"))
							{
								input.Value = choc::value::createFloat32(pinValue);
								pinValueChanged = true;
							}

							deactivateInputIfDragging(wasActive);
						}
						else if (input.Type == PinType::Int)
						{
							static bool wasActive = false;

							ImGui::PushItemWidth(30.0f);
							int pinValue = !input.Value.isVoid() ? input.Value.get<int>() : 0;
							if (ImGui::DragInt("##int", &pinValue, 0.1f))
							{
								input.Value = choc::value::createInt32(pinValue);
								pinValueChanged = true;
							}

							deactivateInputIfDragging(wasActive);
						}
						else if (input.Type == PinType::String)
						{
							static bool wasActive = false;

							static char buffer[128]{};
							if (!input.Value.isVoid())
							{
								memset(buffer, 0, sizeof(buffer));
								memcpy(buffer, input.Value.get<std::string>().data(), std::min(input.Value.get<std::string>().size(), sizeof(buffer)));
							}
							constexpr auto inputTextFlags = ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue;
							ImGui::PushItemWidth(100.0f);
							ImGui::InputText("##edit", buffer, 127, inputTextFlags);

							if (ImGui::IsItemDeactivatedAfterEdit())
							{
								input.Value = choc::value::createString(std::string(buffer));
								pinValueChanged = true;
							}

							deactivateInputIfDragging(wasActive);
						}

						drawItemActivityOutline(2.5f);
						ImGui::PopItemWidth();

						ImGui::Spring(0);
					}
				}

				if (input.Type == PinType::Object && input.Storage != StorageKind::Array)
				{
					if (!GetModel()->IsPinLinked(input.ID))
					{
						// TODO: asset type needs to be retrieved from the model, or from the node

						AssetHandle selected = 0;
						Ref<AudioFile> asset;

						// TODO: position popup below the property button
						//auto canvaslPos = ImGui::GetCursorScreenPos();
						//auto screenPos = ed::ScreenToCanvas(canvaslPos);

						bool assetDropped = false;
						ImGui::SetNextItemWidth(90.0f);

						if (input.Value.isInt64()) // AssetHandle
						{
							selected = static_cast<uint64_t>(input.Value.get<int64_t>());
						}

						if (AssetManager::IsAssetHandleValid(selected))
						{
							asset = AssetManager::GetAsset<AudioFile>(selected);
						}
						// TODO: get supported asset type from the pin
						//		Initialize choc::Value class object with correct asset type using helper function
						if (UI::AssetReferenceDropTargetButton("SoundFile", asset, AssetType::SoundGraphSound, assetDropped))
						{
							AL_CORE_WARN("Asset clicked");
							openAssetPopup = true;

							s_SelectAssetContext = { input.ID, selected };
						}
						drawItemActivityOutline(2.5f);

						if (assetDropped)
						{
							if (auto* pin = GetModel()->FindPin(s_SelectAssetContext.PinID))
							{
								pin->Value = choc::value::Value(static_cast<int64_t>(asset->Handle));
								pinValueChanged = true;
							}
						}
#if 0
						//? This is a bit ugly, but works. Should be changed in the future.
						if (input.Value.isObjectWithClassName("AssetHandle"))
						{
							auto handleStr = input.Value["Value"].get<std::string>();
							selected = std::stoull(handleStr);

							if (AssetManager::IsAssetHandleValid(selected))
							{
								asset = AssetManager::GetAsset<AudioFile>(selected);
							}

							if (asset)
							{
								if (!asset->IsFlagSet(AssetFlag::Missing))
									s_ComboPreview = AssetManager::GetMetadata(asset->Handle).FilePath.stem().string();
								else
									s_ComboPreview = "Missing";
							}
							else
							{
								s_ComboPreview = "Null";
							}
						}

						if (UI::DrawComboPreview(s_ComboPreview.c_str()))
						{
							s_AssetComboSelectedHandle = selected;
							s_AssetComboNode = &node;
							s_AssetComboPin = &input;
							ed::NodeId hoveredNode = ed::GetHoveredNode();
							ImVec2 canvasPosition = ed::GetNodePosition(hoveredNode);
							canvasPosition.y += ed::GetNodeSize(hoveredNode).y;
							s_AssetComboStart = ed::CanvasToScreen(canvasPosition);
							// Uncomment this to have the popup scale with the canvas (I don't recommend it since the font size doesn't scale)
							//s_ComboNodeSize = ed::GetNodeSize(hoveredNode) / ed::GetCurrentZoom();
							s_ShouldAssetComboOpen = true;
						}
#endif
					}
				}

				if (pinValueChanged && GetModel()->onPinValueChanged)
				{
					GetModel()->onPinValueChanged(node.ID, input.ID);
				}

				builder.EndInput();
			}

			// Setting colour of the Message Node input field to dark
			UI::ScopedColor frameBgColour(ImGuiCol_FrameBg, ImVec4{ 0.08f, 0.08f, 0.08f, 1.0f });

			if (isSimple)
			{
				builder.Middle();

				ImGui::Spring(1, 0);
				UI::ScopedColor textColour(ImGuiCol_Text, IM_COL32(210, 210, 210, 255));

				// TODO: handle simple nodes display icon properly
				if (const char* displayIcon = GetIconForSimpleNode(node.Name))
				{
					UI::ScopedColor textColour(ImGuiCol_Text, Colors::Theme::text);
					UI::ScopedFont largeFont(ImGui::GetIO().Fonts->Fonts[1]);
					ImGui::TextUnformatted(displayIcon);
				}
				else
				{
					ImGui::TextUnformatted(node.Name.c_str());
				}

				if (m_ShowNodeIDs)
				{
					ImGui::TextUnformatted(("(" + std::to_string(node.ID) + ")").c_str());
				}

				ImGui::Spring(1, 0);
			}

			for (auto& output : node.Outputs)
			{
				if (!isSimple && output.Type == PinType::Delegate) continue;

				auto alpha = ImGui::GetStyle().Alpha;
				if (m_State->NewLinkPin && !GetModel()->CanCreateLink(m_State->NewLinkPin, &output) && &output != m_State->NewLinkPin)
				{
					alpha = alpha * (48.0f / 255.0f);
				}

				UI::ScopedStyle alphaStyleOverride(ImGuiStyleVar_Alpha, alpha);

				builder.Output(ed::PinId(output.ID));

				// Draw output pin name
				if (!isSimple && !output.Name.empty() && output.Name != "Message")
				{
					ImGui::Spring(0);
					ImGui::TextUnformatted(output.Name.c_str());
				}
				ImGui::Spring(0);
				DrawPinIcon(output, GetModel()->IsPinLinked(output.ID), static_cast<int>(alpha * 255));
				builder.EndOutput();
			}

			builder.End();

			int radius = EditorResources::ShadowTexture->GetHeight();// *1.4;
			UI::DrawShadow(EditorResources::ShadowTexture, radius);
		}
		
		//=============================================================
		/// Comment nodes
		for (auto& node : GetModel()->GetNodes())
		{
			if (node.Type != NodeType::Comment) continue;

			//! This demonstrates low-level custom node drawing

			constexpr float commentAlpha = 0.75f;

			// Need to disable editor shortcuts and drag-selecting while editing or dragging input field
			auto deactivateInputIfDragging = [&](bool& wasActive)
			{
				if (ImGui::IsItemActive() && !wasActive)
				{
					m_State->DraggingInputField = true;
					ed::EnableShortcuts(false);
					wasActive = true;
				}
				else if (!ImGui::IsItemActive() && wasActive)
				{
					m_State->DraggingInputField = false;
					ed::EnableShortcuts(true);
					wasActive = false;
				}
			};

			ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(255, 255, 255, 60));
			ed::PushStyleColor(ed::StyleColor_NodeBorder, ImColor(255, 255, 255, 64));
			ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32_DISABLE);
			ed::BeginNode(ed::NodeId(node.ID));
			{
				UI::ScopedStyle(ImGuiStyleVar_Alpha, commentAlpha);

				UI::ScopedID nodeID(node.ID);
				ImGui::BeginVertical("content");
				ImGui::BeginHorizontal("horizontal");
				{
					UI::ShiftCursorX(6.0f);
					UI::ScopedColor frameColour(ImGuiCol_FrameBg, IM_COL32(255, 255, 255, 0));
					UI::ScopedColor textColour(ImGuiCol_Text, IM_COL32(210, 210, 210, 255));
					UI::ScopedFont largeFont(ImGui::GetIO().Fonts->Fonts[1]);

					static bool wasActive = false;

					static char buffer[256]{};
					memset(buffer, 0, sizeof(buffer));
					memcpy(buffer, node.Name.data(), std::min(node.Name.size(), sizeof(buffer)));

					constexpr auto inputTextFlags = ImGuiInputTextFlags_AutoSelectAll;

					float textWidth = ImGui::CalcTextSize((node.Name + "00").c_str()).x;
					textWidth = std::min(textWidth, node.Size.x - 16.0f);

					ImGui::PushItemWidth(textWidth);
					{
						if (ImGui::InputText("##edit", buffer, 255, inputTextFlags))
						{
							node.Name = buffer;
						}
					}

					ImGui::PopItemWidth();

					deactivateInputIfDragging(wasActive);
				}
				ImGui::EndHorizontal();
				ed::Group(node.Size);
				ImGui::EndVertical();
			}
			ed::EndNode();
			ImGui::PopStyleColor(); // Border
			ed::PopStyleColor(2);

			// Pupup hint when zoomed out
			if (ed::BeginGroupHint(ed::NodeId(node.ID)))
			{
				auto bgAlpha = static_cast<int>(ImGui::GetStyle().Alpha * 255);

				auto min = ed::GetGroupMin();

				ImGui::SetCursorScreenPos(min - ImVec2(-8, ImGui::GetTextLineHeightWithSpacing() + 4));
				ImGui::BeginGroup();
				ImGui::TextUnformatted(node.Name.c_str());
				ImGui::EndGroup();

				auto drawList = ed::GetHintBackgroundDrawList();

				auto hintBounds = UI::GetItemRect();
				auto hintFrameBounds = UI::RectExpanded(hintBounds, 8, 4);

				drawList->AddRectFilled(
					hintFrameBounds.GetTL(),
					hintFrameBounds.GetBR(),
					IM_COL32(255, 255, 255, 64 * bgAlpha / 255), 1.0f);

				drawList->AddRect(
					hintFrameBounds.GetTL(),
					hintFrameBounds.GetBR(),
					IM_COL32(255, 255, 255, 128 * bgAlpha / 255), 1.0f);
			}
			ed::EndGroupHint();
		}


		//=============================================================
		/// Asset pin search popup
		ed::Suspend();
		if (openAssetPopup)
		{
			ImGui::OpenPopup("AssetSearch");
		}

		// TODO: get itme rect translated from canvas to screen coords and positin popup properly
		Ref<AudioFile> asset;
		//static AssetHandle selected;

		// TODO: AssetSearchList should be combined with the button that opens it up.
		//		At the moment they are separate.
		bool clear = false;
		if (UI::Widgets::AssetSearchPopup("AssetSearch", asset->GetStaticType(), s_SelectAssetContext.SelectedAssetHandle, &clear, "Search Asset", ImVec2{ 250.0f, 300.0f }))
		{
			if (auto* pin = GetModel()->FindPin(s_SelectAssetContext.PinID))
			{
				if (clear)
				{
					pin->Value = choc::value::Value();
				}
				else
				{
					pin->Value = choc::value::Value(static_cast<int64_t>(s_SelectAssetContext.SelectedAssetHandle));
				}

				if (GetModel()->onPinValueChanged)
				{
					GetModel()->onPinValueChanged(pin->NodeID, pin->ID);
				}
			}

			s_SelectAssetContext.PinID = 0;
			s_SelectAssetContext.SelectedAssetHandle = 0;
		}
		ed::Resume();
	}

	void NodeGraphEditorBase::DrawPinIcon(const Pin& pin, bool connected, int alpha)
	{
		const int pinIconSize = GetPinIconSize();

		//IconType iconType;
		ImColor  color = GetIconColor(pin.Type);
		color.Value.w = alpha / 255.0f;

		// Draw a highlight if hovering over this pin or its label
		if (ed::PinId(pin.ID) == ed::GetHoveredPin())
		{
			auto* drawList = ImGui::GetWindowDrawList();
			const auto size = ImVec2(static_cast<float>(pinIconSize), static_cast<float>(pinIconSize));
			const auto cursorPos = ImGui::GetCursorScreenPos();
			const auto outline_scale = size.x / 24.0f;
			const auto extra_segments = static_cast<int>(2 * outline_scale); // for full circle
			const auto radius = 0.5f * size.x / 2.0f - 0.5f;
			const auto centre = ImVec2(cursorPos.x + size.x / 2.0f, cursorPos.y + size.y / 2.0f);
			drawList->AddCircleFilled(centre, 0.5f * size.x, IM_COL32(255, 255, 255, 30), 12 + extra_segments);
		}

		// If this pin accepting a link, draw it as connected
		const bool acceptingLink = IsPinAcceptingLink(pin);


		if (pin.Storage == StorageKind::Array)
		{
			ax::Widgets::IconGrid(ImVec2(static_cast<float>(pinIconSize), static_cast<float>(pinIconSize)), connected || acceptingLink, color, ImColor(32, 32, 32, alpha));
		}
		else
		{
			Ref<Texture2D> image;

			if (pin.Type == PinType::Audio)
			{
				image = connected || acceptingLink ? EditorResources::PinAudioConnectIcon : EditorResources::PinAudioDisconnectIcon;
			}
			else if (pin.Type == PinType::Flow)
			{
				image = connected || acceptingLink ? EditorResources::PinFlowConnectIcon : EditorResources::PinFlowDisconnectIcon;
			}
			else
			{
				image = connected || acceptingLink ? EditorResources::PinValueConnectIcon : EditorResources::PinValueDisconnectIcon;
			}

			const float iconWidth = image->GetWidth();
			const float iconHeight = image->GetHeight();
			ax::Widgets::ImageIcon(ImVec2(iconWidth, iconHeight), UI::GetTextureID(image), connected, static_cast<float>(pinIconSize), color, ImColor(32, 32, 32, alpha));
		}
	}


	//=============================================================================================
	/// Demo Node Graph Editor
	DemoNodeGraphEditor::DemoNodeGraphEditor() = default;
	DemoNodeGraphEditor::~DemoNodeGraphEditor() = default;

	ImGuiWindowFlags DemoNodeGraphEditor::GetWindowFlags()
	{
		return ImGuiWindowFlags_NoCollapse;
	}

	NodeEditorModel* DemoNodeGraphEditor::GetModel()
	{
		return m_Model.get();
	}

	void DemoNodeGraphEditor::SetAsset(const Ref<Asset>& asset)
	{
		// NOTE(Peter): Why... Use the reference counted object instead of allocating an entirely new object...
		m_Model = std::make_unique<DemoNodeEditorModel>(asset.As<SoundGraphAsset>());
		NodeGraphEditorBase::SetAsset(asset);
	}

	const char* DemoNodeGraphEditor::GetIconForSimpleNode(const std::string& simpleNodeIdentifier) const
	{
		if (choc::text::contains(simpleNodeIdentifier, "Mult")) return "MULT";
		if (choc::text::contains(simpleNodeIdentifier, "Less")) return "<";

		return nullptr;
	}

	void DemoNodeGraphEditor::OnRender()
	{
		ImGui::SetNextWindowClass(GetWindowClass());
		ImGui::Begin("Toolbar", nullptr, ImGuiWindowFlags_NoCollapse);
		EnsureWindowIsDocked(ImGui::GetCurrentWindow());
		{
			DrawToolbar();
		}
		ImGui::End(); // Toolbar

		ImGui::SetNextWindowClass(GetWindowClass());
		ImGui::Begin("Graph Details", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse);
		EnsureWindowIsDocked(ImGui::GetCurrentWindow());
		{
			DrawDetailsPanel();
		}
		ImGui::End(); // VariablesPanel
	}

	void DemoNodeGraphEditor::DrawToolbar()
	{
		auto* drawList = ImGui::GetWindowDrawList();

		UI::ShiftCursorX(5.0f);

		// Compile Button
		{
			const int compileIconWidth = EditorResources::CompileIcon->GetWidth() * 0.9f;
			const int compileIconHeight = EditorResources::CompileIcon->GetWidth() * 0.9f;
			if (ImGui::InvisibleButton("compile", ImVec2(compileIconWidth, compileIconHeight)))
			{
				m_Model->CompileGraph();
			}
			UI::DrawButtonImage(EditorResources::CompileIcon, IM_COL32(235, 165, 36, 200),
											   IM_COL32(235, 165, 36, 255),
											   IM_COL32(235, 165, 36, 120));

			UI::SetTooltip("Compile");
		}

		ImGui::SameLine(0, 10.0f);

		// Save Button
		{
			const int saveIconWidth = EditorResources::SaveIcon->GetWidth();
			const int saveIconHeight = EditorResources::SaveIcon->GetWidth();

			if (ImGui::InvisibleButton("saveGraph", ImVec2(saveIconWidth, saveIconHeight)))
			{
				m_Model->SaveAll();
			}
			constexpr int iconOffset = 4;
			auto iconRect = UI::GetItemRect();
			iconRect.Min.y += iconOffset;
			iconRect.Max.y += iconOffset;

			UI::DrawButtonImage(EditorResources::SaveIcon, IM_COL32(102, 204, 163, 200),
											IM_COL32(102, 204, 163, 255),
											IM_COL32(102, 204, 163, 120), iconRect);

			UI::SetTooltip("Save graph");
		}
	}

	void DemoNodeGraphEditor::DrawDetailsPanel()
	{
		const auto& io = ImGui::GetIO();
		auto boldFont = io.Fonts->Fonts[0];

		std::vector<ed::NodeId> selectedNodes;
		std::vector<ed::LinkId> selectedLinks;
		selectedNodes.resize(ed::GetSelectedObjectCount());
		selectedLinks.resize(ed::GetSelectedObjectCount());

		const int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
		const int linkCount = ed::GetSelectedLinks(selectedLinks.data(), static_cast<int>(selectedLinks.size()));

		selectedNodes.resize(nodeCount);
		selectedLinks.resize(linkCount);

		UI::ShiftCursorY(12.0f);
		{
			ImGui::CollapsingHeader("##NODES", ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_Leaf);
			UI::DrawBorderHorizontal();
			ImGui::SetItemAllowOverlap();
			ImGui::SameLine();
			UI::ShiftCursorX(-8.0f);
			ImGui::Text("NODES");
		}

		if (ImGui::BeginListBox("##nodesListBox", ImVec2(FLT_MIN, 0)))
		{
			for (auto& node : m_Model->GetNodes())
			{
				UI::ScopedID nodeID(node.ID);
				auto start = ImGui::GetCursorScreenPos();

				bool isSelected = std::ranges::find(selectedNodes, ed::NodeId(node.ID)) != selectedNodes.end();
				if (ImGui::Selectable((node.Name + "##" + std::to_string(node.ID)).c_str(), &isSelected))
				{
					if (io.KeyCtrl)
					{
						if (isSelected)
						{
							ed::SelectNode(ed::NodeId(node.ID), true);
						}
						else
						{
							ed::DeselectNode(ed::NodeId(node.ID));
						}
					}
					else
					{
						ed::SelectNode(ed::NodeId(node.ID), false);
					}

					ed::NavigateToSelection();
				}
				if (UI::IsItemHovered() && !node.State.empty())
				{
					ImGui::SetTooltip("State: %s", node.State.c_str());
				}

				//? Display node IDs
				/*auto id = std::string("(") + std::to_string(node.ID) + ")";
				auto textSize = ImGui::CalcTextSize(id.c_str(), nullptr);

				ImGui::SameLine();
				ImGui::SetCursorPosX(ImGui::GetContentRegionMax().x - textSize.x);
				ImGui::Text(id.c_str());*/
			}

			ImGui::EndListBox();
		}
	}
}
