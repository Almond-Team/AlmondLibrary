#include "alpch.h"
#include "NodeEditorModel.h"

#include "Almond/Asset/AssetManager.h"

#include "choc/text/choc_StringUtilities.h"

#include <sstream>

namespace Almond
{
    //=============================================================================
    /// IDs

#pragma region IDs

    uintptr_t NodeEditorModel::GetIDFromString(const std::string& idString) const
    {
        std::stringstream stream(idString);
        uintptr_t ret;
        stream >> ret;
        return ret;
    }

    void NodeEditorModel::AssignIds(Node* node)
    {
        node->ID = UUID();

        for (auto& input : node->Inputs)
        {
            input.ID = UUID();
        }

        for (auto& output : node->Outputs)
        {
            output.ID = UUID();
        }
    }

    void NodeEditorModel::OnNodeSpawned(Node* node)
    {
        if (node)
        {
            AssignIds(node);
            GetNodes().push_back(*node);
            delete node;
        }
    }

#pragma endregion IDs


    //=============================================================================
    /// Find items

#pragma region Find objects

    Node* NodeEditorModel::FindNode(const UUID& id)
    {
        for (auto& node : GetNodes())
        {
            if (node.ID == id) return &node;
        }

        return nullptr;
    }

    const Node* NodeEditorModel::FindNode(const UUID& id) const
    {
        for (auto& node : GetNodes())
        {
            if (node.ID == id) return &node;
        }

        return nullptr;
    }

    Link* NodeEditorModel::FindLink(const UUID& id)
    {
        for (auto& link : GetLinks())
        {
            if (link.ID == id) return &link;
        }

        return nullptr;
    }

    const Link* NodeEditorModel::FindLink(const UUID& id) const
    {
        for (auto& link : GetLinks())
        {
            if (link.ID == id) return &link;
        }

        return nullptr;
    }

    Pin* NodeEditorModel::FindPin(UUID id)
    {
        if (!id) return nullptr;

        for (auto& node : GetNodes())
        {
            for (auto& pin : node.Inputs)
            {
                if (pin.ID == id) return &pin;
            }

            for (auto& pin : node.Outputs)
            {
                if (pin.ID == id) return &pin;
            }
        }

        return nullptr;
    }

    const Pin* NodeEditorModel::FindPin(UUID id) const
    {
        if (!id) return nullptr;

        for (auto& node : GetNodes())
        {
            for (auto& pin : node.Inputs)
            {
                if (pin.ID == id) return &pin;
            }

            for (auto& pin : node.Outputs)
            {
                if (pin.ID == id) return &pin;
            }
        }

        return nullptr;
    }

#pragma endregion Find items


    //=============================================================================
    /// Links

#pragma region Links

    Link* NodeEditorModel::GetLinkConnectedToPin(const UUID& pinID)
    {
        if (!pinID) return nullptr;

        for (auto& link : GetLinks())
        {
            if (link.StartPinID == pinID || link.EndPinID == pinID) return &link;
        }

        return nullptr;
    }

    const Link* NodeEditorModel::GetLinkConnectedToPin(UUID pinID) const
    {
        if (!pinID) return nullptr;

        for (auto& link : GetLinks())
        {
            if (link.StartPinID == pinID || link.EndPinID == pinID) return &link;
        }

        return nullptr;
    }

    const Node* NodeEditorModel::GetNodeForPin(UUID pinID) const
    {
        if (!pinID) return nullptr;

        for (const auto& node : GetNodes())
        {
            for (auto& pin : node.Inputs)
            {
                if (pin.ID == pinID) return &node;
            }

            for (auto& pin : node.Outputs)
            {
                if (pin.ID == pinID) return &node;
            }
        }

        return nullptr;
    }

    bool NodeEditorModel::IsPinLinked(const UUID& pinID)
    {
        return GetLinkConnectedToPin(pinID) != nullptr;
    }

    void NodeEditorModel::DeleteDeadLinks(UUID nodeId)
    {
        auto wasConnectedToTheNode = [&](const Link& link)
        {
            return (!FindPin(link.StartPinID)) || (!FindPin(link.EndPinID))
                    || FindPin(link.StartPinID)->NodeID == nodeId
                    || FindPin(link.EndPinID)->NodeID == nodeId;
        };

        auto& links = GetLinks();

        // Clear pin value
        std::ranges::for_each(links, [&](const Link& link)
        {
            if (FindPin(link.StartPinID)->NodeID == nodeId)
            {
                if (auto* pin = FindPin(link.EndPinID))
                {
                    pin->Value = choc::value::Value();
                }
            }

        });

        const auto removeIt = std::ranges::remove_if(links, wasConnectedToTheNode).begin();
        const bool linkRemoved = removeIt != links.end();

        links.erase(removeIt, links.end());

        if (linkRemoved)
        {
            OnLinkDeleted();
        }
    }

    NodeEditorModel::LinkQueryResult NodeEditorModel::CanCreateLink(Pin* startPin, Pin* endPin)
    {
        if (!startPin)                             return LinkQueryResult::InvalidStartPin;
        if (!endPin)                               return LinkQueryResult::InvalidEndPin;
        if (endPin == startPin)                    return LinkQueryResult::SamePin;
        if (endPin->NodeID == startPin->NodeID)  return LinkQueryResult::SameNode;
        if (endPin->Kind == startPin->Kind)        return LinkQueryResult::IncompatiblePinKind;
        if (endPin->Storage != startPin->Storage)  return LinkQueryResult::IncompatibleStorageKind;
        if (endPin->Type != startPin->Type)        return LinkQueryResult::IncompatibleType;

        return LinkQueryResult::CanConnect;
    }

    void NodeEditorModel::CreateLink(const Pin* startPin, Pin* endPin)
    {
        AL_CORE_ASSERT(startPin && endPin);

        auto& links = GetLinks();

        links.emplace_back(Link(UUID(), startPin->ID, endPin->ID));
        links.back().Color = GetIconColor(startPin->Type);

        // Clear pin value
        endPin->Value = choc::value::Value(); //? this is not ideal, as it clears the type as well

        OnLinkCreated(links.back().ID);
    }

    void NodeEditorModel::RemoveLink(UUID linkId)
    {
        auto& links = GetLinks();

        if (const auto id = std::ranges::find_if(links, [linkId](auto& link) { return link.ID == linkId; }); id != links.end())
        {
            // Clear pin value
            if (auto* endPin = FindPin(id->EndPinID))
            {
                endPin->Value = choc::value::Value();
            }

            links.erase(id);

            OnLinkDeleted();
        }
    }

#pragma endregion Links


    //=============================================================================
    /// Nodes

#pragma region Nodes

    void NodeEditorModel::RemoveNode(UUID nodeId)
    {
        auto& nodes = GetNodes();

        if (const auto id = std::ranges::find_if(nodes, [nodeId](auto& node) { return node.ID == nodeId; }); id != nodes.end())
        {
            DeleteDeadLinks(nodeId);
            nodes.erase(id);

            // When a node is deleted not from the end of the vector,
            // nodes after it are moved back, which changes their address.
            // In this case we need to rebuild nodes, i.e. assign new
            // pointers to owner nodes to each pin.
            BuildNodes();

            OnNodeDeleted();
        }
    }

    void NodeEditorModel::RemoveNodes(const std::vector<UUID>& nodeIds)
    {
        auto& nodes = GetNodes();

        for (const auto& id : nodeIds)
        {
            DeleteDeadLinks(id);
        }

        const auto it = std::ranges::remove_if(nodes, [&nodeIds](auto& node)
        {
            for (const auto& id : nodeIds)
            {
                if (node.ID == id) return true;
            }
            return false;
        }).begin();

        if (it != nodes.end())
        {
            nodes.erase(it, nodes.end());

            // When a node is deleted not from the end of the vector,
            // nodes after it are moved back, which changes their address.
            // In this case we need to rebuild nodes, i.e. assign new
            // pointers to owner nodes to each pin.
            BuildNodes();

            OnNodeDeleted();
        }
    }

    void NodeEditorModel::BuildNode(Node* node)
    {
        for (auto& input : node->Inputs)
        {
            input.NodeID = node->ID;
            input.Kind = PinKind::Input;
        }

        for (auto& output : node->Outputs)
        {
            output.NodeID = node->ID;
            output.Kind = PinKind::Output;
        }
    }

    void NodeEditorModel::BuildNodes()
    {
        for (auto& node : GetNodes())
        {
            BuildNode(&node);
        }
    }

    Node* NodeEditorModel::CreateNode(const std::string& category, const std::string& typeID)
    {
        const std::string safeTypeName = choc::text::replace(typeID, " ", "_");
        const std::string safeCategory = choc::text::replace(category, " ", "_");

        OnNodeSpawned(GetNodeFactory()->SpawnNode(safeCategory, safeTypeName));
        //BuildNode(&GetNodes().back());
        // std::vector of nodes migh have reallocated when resized to add new node,
        // so pointers might have been invalidated
        BuildNodes();

        OnNodeCreated();

        return &GetNodes().back();
    }

#pragma endregion Nodes


    //=============================================================================
    /// Serialization

#pragma region Serialization

    void NodeEditorModel::SaveAll()
    {
        Serialize();
    }

    void NodeEditorModel::LoadAll()
    {
        Deserialize();
        BuildNodes();
    }

#pragma endregion Serialization


    //=============================================================================
    /// Model Interface

    void NodeEditorModel::CompileGraph()
    {
        OnCompileGraph();
    }
        
}