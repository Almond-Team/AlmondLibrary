#include "alpch.h"
#include "SoundGraphNodeEditorModel.h"

#include "SoundGraphGraphEditor.h"

#include "Almond/Audio/SoundGraph/SoundGraph.h"
#include "Almond/Audio/SoundGraph/SoundGraphSource.h"
#include "Almond/Audio/SoundGraph/GraphGeneration.h"

#include "Almond/Asset/AssetManager.h"
#include "Almond/Library/Library.h"

#include "Almond/Audio/AudioEngine.h"

#include "imgui-node-editor/imgui_node_editor.h"

#include "choc/text/choc_UTF8.h"
#include "choc/text/choc_Files.h"


static constexpr auto MAX_NUM_CACHED_GRAPHS = 256; // TODO: get this value from somewhere reasonable

namespace Almond
{
    //static const char* s_PatchDirectory = "Resources/Cache/Shader/ShaderRegistry.cache";

    SoundGraphNodeEditorModel::SoundGraphNodeEditorModel(const Ref<SoundGraphAsset>& graphAsset)
        : m_GraphAsset(graphAsset)
    {
        // Initialize preview player
        m_SoundGraphSource = CreateScope<SoundGraphSource>();
        Audio::AudioCallback::BusConfig busConfig;
        busConfig.InputBuses.push_back(2);
        busConfig.OutputBuses.push_back(2);
        m_SoundGraphSource->Initialize(MiniAudioEngine::GetMiniaudioEngine(), busConfig);

        // Need to make sure the Context / Player is running before posting any events or parameter changes
        m_SoundGraphSource->StartNode();
		
		// Deserialize. Check if we have compiled graph prototype in cache
		std::filesystem::path cacheDirectory = Library::GetCacheDirectory() / "SoundGraph";
		m_Cache = CreateScope<SoundGraphCache>(cacheDirectory, MAX_NUM_CACHED_GRAPHS);
		
		Deserialize();

		onPinValueChanged = [&](const UUID& nodeID, const UUID& pinID) { InvalidatePlayer(); };

        onCompile = [&] (Ref<Asset>& graphAsset)
        {
            Ref<SoundGraphAsset> graph = graphAsset.As<SoundGraphAsset>();
            const AssetMetadata& md = AssetManager::GetMetadata(graph);
            const std::string name = md.FilePath.stem().string();

            const SoundGraph::GraphGeneratorOptions options
            {
                name,
                0,
                2,
                graphAsset,
                this,
				m_Cache.get()
            };

            Sort();

            auto soundGraphPrototype = SoundGraph::ConstructPrototype(options, graph->WaveSources);

            if (!soundGraphPrototype) return false;
            
            //? DBG
#if 0
            if (auto* node = soundGraph->FindNodeByID(7220023940811122597))
            {
                AL_CORE_WARN("======================");
                AL_CORE_WARN("NODE DUMP");
                AL_CORE_WARN("Original Before Cloned");
                AL_CORE_TRACE("----------------------");
                AL_CORE_TRACE("{}", node->dbgName);
                for (const auto& [id, value] : node->Ins)
                {
                    AL_CORE_TRACE("[{0}] {1}", (const char*)id, choc::json::toString(value));
                }
                AL_CORE_TRACE("----------------------");
            }
#endif
            auto soundGraph = SoundGraph::CreateInstance(soundGraphPrototype);

            // Return if failed to "compile" or validate graph
            if (!soundGraph) return false;

            graph->Prototype = soundGraphPrototype;// Ref<SoundGraph::SoundGraph>::Create(soundGraph); // TODO: need to implement copying sound graph prototype

            // TODO: cache constructed Prototype

            // TODO: validate Prototype graph

            // 4. Prepare streaming wave sources
            m_SoundGraphSource->SuspendProcessing(true);
            m_SoundGraphSource->UninitializeDataSources();
            m_SoundGraphSource->InitializeDataSources(graph->WaveSources);

            // 5. Update preview player with the new compiled patch player
            m_SoundGraphSource->ReplacePlayer(soundGraph);
            m_SoundGraphSource->SuspendProcessing(false);

            // 6. Initialize player's default parameter values (graph "preset")
            if (soundGraph)
            {
	            const bool parametersSet = m_SoundGraphSource->ApplyParameterPreset(graph->GraphInputs);

                // Preset must match parameters (input events) of the compiled patch player 
                AL_CORE_ASSERT(parametersSet);
            }

            return soundGraph != nullptr;
        };

        onPlay = [&]
        {
            if (m_SoundGraphSource->IsSuspended())
            {
                m_SoundGraphSource->SuspendProcessing(false);
            }

            if (m_SoundGraphSource->SendPlayEvent())
            {
                AL_CORE_INFO("Posted Play");
            }
        };

        onStop = [&]
        {
            if (Ref<SoundGraph::SoundGraph> graph = m_SoundGraphSource->GetGraph())
            {
                // TODO: fade out before stopping?
                // TODO: clear buffer
                m_SoundGraphSource->SendStopEvent();

                m_SoundGraphSource->SuspendProcessing(true);
                graph->Reset();                                // TODO: reset graph to Initial state
                m_SoundGraphSource->SuspendProcessing(false); // Probably unnecessary if the graph is stopped?

                // Need to reinitialize parameters after the player has been reset
                bool parametersSet = m_SoundGraphSource->ApplyParameterPreset(m_GraphAsset->GraphInputs);

                // Preset must match parameters (input events) of the compiled patch player 
                AL_CORE_ASSERT(parametersSet);
            }
        };
    }

    SoundGraphNodeEditorModel::~SoundGraphNodeEditorModel()
    {
        m_SoundGraphSource->Uninitialize();
    }

    bool SoundGraphNodeEditorModel::SaveGraphState(const char* data, size_t size)
    {
        m_GraphAsset->GraphState = data;
        return true;
    }

    const std::string& SoundGraphNodeEditorModel::LoadGraphState()
    {
        return m_GraphAsset->GraphState;
    }

    void SoundGraphNodeEditorModel::OnCompileGraph()
    {
        AL_CORE_INFO("Compiling graph...");

        SaveAll();

        if (onCompile)
        {
            auto asset = m_GraphAsset.As<Asset>();
            if (onCompile(asset))
            {
                m_PlayerDirty = false;

                AL_CORE_INFO("Graph has been compiled.");
                if (onCompiledSuccessfully)
                {
                    onCompiledSuccessfully();
                }

                // Saving newly created prototype.
                // If failed to compile, the old prototype is going to be used
                // for playback
                SaveAll();
            }
            else
            {
                AL_CORE_ERROR("Failed to compile graph!");
            }
        }
        else
        {
            AL_CORE_ERROR("Failed to compile graph!");
        }
    }

    void SoundGraphNodeEditorModel::OnNodeCreated()
    {
        InvalidatePlayer();

        if (onNodeCreated)
        {
            onNodeCreated();
        }
    }

    void SoundGraphNodeEditorModel::OnNodeDeleted()
    {
        InvalidatePlayer();

        if (onNodeDeleted)
        {
            onNodeDeleted();
        }
    }

    void SoundGraphNodeEditorModel::OnLinkCreated(UUID linkID)
    {
        // If pin is connected to Graph Input getter node,
        // set its name as the value for this pin
        if (const auto* link = FindLink(linkID))
        {
            const auto* startPin = FindPin(link->StartPinID);
            auto* endPin = FindPin(link->EndPinID);
            const auto* endNode = FindNode(endPin->NodeID);

            AL_CORE_ASSERT(startPin && endPin && endNode);

            if (m_GraphAsset->GraphInputs.HasValue(startPin->Name))
            {
                endPin->Value = choc::value::Value(startPin->Name);
                if (onPinValueChanged)
                {
                    onPinValueChanged(endNode->ID, endPin->ID);
                }
            }

        }

        InvalidatePlayer();

        if (onLinkCreated)
        {
            onLinkCreated(linkID);
        }
    }

    void SoundGraphNodeEditorModel::OnLinkDeleted()
    {
        InvalidatePlayer();

        if (onLinkDeleted)
        {
            onLinkDeleted();
        }
    }

    void SoundGraphNodeEditorModel::InvalidatePlayer()
    {
        m_PlayerDirty = true;
    }

    // TODO: move this out to some sort of SoundGraph Utils header
    namespace Keyword
    {
        // TODO: change these for the new SoundGraph
#define SoundGraph_KEYWORDS(X) \
        X("if")         X("do")         X("for")        X("let") \
        X("var")        X("int")        X("try")        X("else") \
        X("bool")       X("true")       X("case")       X("enum") \
        X("loop")       X("void")       X("while")      X("break") \
        X("const")      X("int32")      X("int64")      X("float") \
        X("false")      X("using")      X("fixed")      X("graph") \
        X("input")      X("event")      X("class")      X("catch") \
        X("throw")      X("output")     X("return")     X("string") \
        X("struct")     X("import")     X("switch")     X("public") \
        X("double")     X("private")    X("float32")    X("float64") \
        X("default")    X("complex")    X("continue")   X("external") \
        X("operator")   X("processor")  X("namespace")  X("complex32") \
        X("complex64")  X("connection")

        struct Matcher
        {
            static bool Match(std::string_view name) noexcept
            {

#define SoundGraph_COMPARE_KEYWORD(str) if (name.length() == (int) sizeof (str) - 1 && choc::text::startsWith(name, (str))) return true;
                SoundGraph_KEYWORDS(SoundGraph_COMPARE_KEYWORD)
#undef SoundGraph_COMPARE_KEYWORD
                    return false;
            }
        };
    }

    bool SoundGraphNodeEditorModel::IsGraphInputNameValid(std::string_view name) const noexcept
    {
        return !m_GraphAsset->GraphInputs.HasValue(name)
            && !m_GraphAsset->GraphInputs.HasValue(choc::text::replace(std::string(name), " ", ""))
            && !Keyword::Matcher::Match(choc::text::replace(std::string(name), " ", ""));
    }

    void SoundGraphNodeEditorModel::Sort()
    {
        struct BackTraverser
        {
            // Should return 'false' to stop traversing
            using TraverseFn = std::function<bool(const Node*)>;
            BackTraverser(SoundGraphNodeEditorModel& model, const Node* context, TraverseFn func)
            {
                auto traverse = [&](const Node* ctxt, auto& traverse) -> bool
                {
                    for (auto& input : ctxt->Inputs)
                    {
                        // TODO: function to GetNodesConnectedToNode
                        // TODO: function GetNodeConnectedToPin
                        // TODO: function GetLinksConnectedToNode

                        const Link* link = model.GetLinkConnectedToPin(input.ID);
                        if (!link) continue;

                        const Pin* pin = model.FindPin(link->StartPinID);
                        if (!pin) continue;

                        Node* node = model.FindNode(pin->NodeID);
                        if (!node) continue;

                        if (!func(node)) return false;

                        if (!traverse(node, traverse)) return false;
                    }

                    return true;
                };

                if (context)
                {
                    traverse(context, traverse);
                }
            }
        };

        // Sort Nodes

        std::vector<Node> sortedNodes = m_GraphAsset->Nodes;
        std::ranges::sort(sortedNodes, [&](const Node& first, const Node& second)
        {
            bool isLess = false;
            BackTraverser sorter(*this, &second, [&first, &isLess](const Node* context)
             {
                 if (*context == first)
                 {
                     isLess = true;
                     return false;
                 }
                 return true;
             });
            return isLess;
        });

        m_GraphAsset->Nodes = sortedNodes;

        // Sort Links
        std::vector<Link> sortedLinks = m_GraphAsset->Links;
        std::ranges::sort(sortedLinks, [&](const Link& first, const Link& second)
        {
            bool isLess = false;

            auto getIndex = [](auto vec, auto valueFunc)
            {
                auto it = std::find_if(vec.begin(), vec.end(), valueFunc);
                AL_CORE_ASSERT(it != vec.end());
                return it - vec.begin();
            };

            const Node* node1 = GetNodeForPin(first.StartPinID);
            const Node* node2 = GetNodeForPin(second.StartPinID);

            //if (node1 == node2)
            {
                // TODO: check index of pins in the nodes
            }

            const size_t index1 = getIndex(m_GraphAsset->Nodes, [node1](const Node& n) { return n.ID == node1->ID; });
            const size_t index2 = getIndex(m_GraphAsset->Nodes, [node2](const Node& n) { return n.ID == node2->ID; });

            if (index1 != index2)
            {
                isLess = index1 < index2;
            }
            else
            {
                const Node* nodeEnd1 = GetNodeForPin(first.EndPinID);
                const Node* nodeEnd2 = GetNodeForPin(second.EndPinID);

                //if (nodeEnd1 == nodeEnd2)
                {
                    // TODO: check index of pins in the nodes
                }

                const size_t indexEnd1 = getIndex(m_GraphAsset->Nodes, [node1](const Node& n) { return n.ID == node1->ID; });
                const size_t indexEnd2 = getIndex(m_GraphAsset->Nodes, [node2](const Node& n) { return n.ID == node2->ID; });

                //if (indexEnd1 == indexEnd2)
                {
                    // TODO: check index of pins in the nodes
                }

                isLess = indexEnd1 < indexEnd2;
            }

            return isLess;
        });

        m_GraphAsset->Links = sortedLinks;
    }

	void SoundGraphNodeEditorModel::Deserialize()
	{
		BuildNodes();

		// If we have cached prototype, create graph playback instance
		if (!m_GraphAsset->CachedPrototype.empty())
		{
			// TODO: check if m_GraphAsset is newer than cached prototype, if yes, potentially invalidate cache

			const AssetMetadata& md = AssetManager::GetMetadata(m_GraphAsset);
			const std::string name = md.FilePath.stem().string();

			if (const Ref<SoundGraph::Prototype> prototype = m_Cache->ReadPrototype(name.c_str()))
			{
				auto soundGraph = SoundGraph::CreateInstance(prototype);
				// Return if failed to "compile" or validate graph
				if (!soundGraph) return;

				m_GraphAsset->Prototype = prototype;
				
				// TODO: validate Prototype graph

				// 4. Prepare streaming wave sources
				m_SoundGraphSource->SuspendProcessing(true);
				m_SoundGraphSource->UninitializeDataSources();
				m_SoundGraphSource->InitializeDataSources(m_GraphAsset->WaveSources);

				// 5. Update preview player with the new compiled patch player
				m_SoundGraphSource->ReplacePlayer(soundGraph);
				m_SoundGraphSource->SuspendProcessing(false);

				// 6. Initialize player's default parameter values (graph "preset")
				if (soundGraph)
				{
                    const bool parametersSet = m_SoundGraphSource->ApplyParameterPreset(m_GraphAsset->GraphInputs);

					// Preset must match parameters (input events) of the compiled patch player 
					AL_CORE_ASSERT(parametersSet);

					m_PlayerDirty = false;
				}
			}
		}
	}


    void SoundGraphNodeEditorModel::AddInputToGraph(const choc::value::ValueView& value)
    {
		const std::string name = Utils::AddSuffixToMakeUnique("New Input", [&](const std::string& s)
		 {
			 auto inputs = m_GraphAsset->GraphInputs.GetNames();
			 return std::ranges::any_of(inputs, [&s](const std::string name) { return name == s; });
		 });

        m_GraphAsset->GraphInputs.Set(name, value);

        InvalidatePlayer();

        //? DBG
        //AL_CORE_WARN("Added Input {} to the graph. Inputs:", name);
        //AL_LOG_TRACE(m_GraphInputs.ToJSON());
    }
    void SoundGraphNodeEditorModel::RemoveInputFromGraph(const std::string& name)
    {
        m_GraphAsset->GraphInputs.Remove(name);

        std::vector<UUID> nodesToDelete;

        for (auto& node : m_GraphAsset->Nodes)
        {
            if (node.Name == "Input") //? not ideal to have string literal like this
            {
                // Graph Input node can only have one output
                Pin& output = node.Outputs[0];

                if (output.Name == name)
                {
                    nodesToDelete.push_back(node.ID);
                }
            }
        }

        RemoveNodes(nodesToDelete);

        InvalidatePlayer();

        //? DBG
        //AL_CORE_WARN("Removed Input {} from the graph. Inputs:", name);
    }

    void SoundGraphNodeEditorModel::OnGraphInputNameChanged(const std::string& oldName, const std::string& newName)
    {
        for (auto& node : m_GraphAsset->Nodes)
        {
            if (node.Name == "Input") //? not ideal to have string literal like this
            {
                // Graph Input node can only have one output
                Pin& output = node.Outputs[0];

                if (output.Name == oldName)
                {
                    output.Name = newName;

                    if (const Link* link = GetLinkConnectedToPin(output.ID))
                    {
                        if (Pin* endPin = FindPin(link->EndPinID))
                        {
                            endPin->Value = choc::value::createString(newName);
                        }
                    }
                }

                InvalidatePlayer();
            }
        }
    }

    void SoundGraphNodeEditorModel::OnGraphInputTypeChanged(const std::string& inputName)
    {
        const auto newVariable = m_GraphAsset->GraphInputs.GetValue(inputName);

        const bool isArray = newVariable.isArray();
        const std::pair<PinType, StorageKind> type = SoundGraphNodeGraphEditor::GetPinTypeAndStorageKindForValue(newVariable);

        for (auto& node : m_GraphAsset->Nodes)
        {
            if (node.Name == "Input")
            {
                auto& output = node.Outputs[0];
                if (output.Name == inputName)
                {
                    output.Type = type.first;
                    output.Storage = type.second;
                    output.Value = newVariable; // TODO: should use one or the other
<<<<<<< HEAD
                    node.Color = SoundGraphNodeGraphEditor::GetTypeColor(newVariable);
=======
                    node.Color = SoundGraphNodeGraphEditor::GetTypeColour(newVariable);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

                    if (IsPinLinked(output.ID))
                    {
                        if (Link* connectedLink = GetLinkConnectedToPin(output.ID))
                        {
                            ax::NodeEditor::DeleteLink(ax::NodeEditor::LinkId(connectedLink->ID));
                            RemoveLink(connectedLink->ID);
                        }
                    }

                    InvalidatePlayer();
                }
            }
        }
    }

    void SoundGraphNodeEditorModel::OnGraphInputValueChanged(const std::string& inputName)
    {
        const auto newValue = m_GraphAsset->GraphInputs.GetValue(inputName);

        // If wave asset input changed, need to initialize audio data readers for new files
        // which we do when recompiling.
        // TODO: perhaps we could somehow do a clean swap of the readers while the player is playing?
        if (newValue.isObjectWithClassName("AssetHandle") || (newValue.isArray() && newValue[0].isObjectWithClassName("AssetHandle")))
        {
            InvalidatePlayer();
        }

        // Set Outputing value for the "Graph Input" node
        for (auto& node : m_GraphAsset->Nodes)
        {
            if (node.Name == "Input")
            {
                auto& output = node.Outputs[0];
                if (output.Name == inputName)
                {
                    output.Value = newValue;
                }
            }
        }

        // If player is dirty, need to recompile it first and update the parameter set
        // before sending new values from the GUI
        if (!IsPlayerDirty())
        {
            // Call parameter change for the live preview player
            const bool set = m_SoundGraphSource->SetParameter(choc::text::replace(inputName, " ", ""), newValue);
            AL_CORE_ASSERT(set);
        }
    }

    Node* SoundGraphNodeEditorModel::SpawnGraphInputNode(const std::string& inputName)
    {
        if (!m_GraphAsset->GraphInputs.HasValue(inputName))
        {
            AL_CORE_ERROR("SpawnGraphInputNode() - input with the name \"{}\" doesn't exist!", inputName);
            return nullptr;
        }

        //? Should GetValue() return it by reference?
        choc::value::Value input = m_GraphAsset->GraphInputs.GetValue(inputName);

<<<<<<< HEAD
        const ImColor typeColour = SoundGraphNodeGraphEditor::GetTypeColor(input);
=======
        const ImColor typeColour = SoundGraphNodeGraphEditor::GetTypeColour(input);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
        std::pair<PinType, StorageKind> type = SoundGraphNodeGraphEditor::GetPinTypeAndStorageKindForValue(input);

        if (input.isVoid())
        {
            AL_CORE_ERROR("SpawnGraphInputNode() - invalid Graph Input value to spawn Graph Input node.");
            return nullptr;
        }

        auto* node = new Node(0, "Input", typeColour);
        node->Category = "Graph Input";

        node->Outputs.emplace_back(0, inputName.c_str(), type.first, type.second, input);

        OnNodeSpawned(node);
        //BuildNode(&GetNodes().back());
        // std::vector of nodes migh have reallocated when resized to add new node,
        // so pointers might have been invalidated
        BuildNodes();

        OnNodeCreated();

        return &GetNodes().back();
    }

    uint64_t SoundGraphNodeEditorModel::GetCurrentPlaybackFrame() const
    {
        if (!m_SoundGraphSource) return 0;

        return m_SoundGraphSource->GetCurrentFrame();
    }
}
