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

        for (const auto& input : node->Inputs)
        {
	        input->ID = UUID();
        }

        for (const auto& output : node->Outputs)
        {
	        output->ID = UUID();
        }
    }

    void NodeEditorModel::OnNodeSpawned(Node* node)
    {
        if (node)
        {
            AssignIds(node);
            GetNodes().push_back(node);
        }
    }

#pragma endregion IDs


    //=============================================================================
    /// Find items

#pragma region Find objects

    Node* NodeEditorModel::FindNode(const UUID& id)
    {
        for (const auto& node : GetNodes())
        {
	        if (node->ID == id) return node;
        }

        return nullptr;
    }

    const Node* NodeEditorModel::FindNode(const UUID& id) const
    {
        for (auto& node : GetNodes())
        {
	        if (node->ID == id) return node;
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

	Pin* NodeEditorModel::FindPin(const UUID& id)
	{
		if (!id) return nullptr;

		for (const auto& node : GetNodes())
		{
			for (const auto& pin : node->Inputs)
			{
				if (pin->ID == id) return pin;
			}

			for (const auto& pin : node->Outputs)
			{
				if (pin->ID == id) return pin;
			}
		}

		return nullptr;
	}

	const Pin* NodeEditorModel::FindPin(const UUID& id) const
	{
		if (!id) return nullptr;

		for (auto& node : GetNodes())
		{
			for (const auto& pin : node->Inputs)
			{
				if (pin->ID == id) return pin;
			}

			for (const auto& pin : node->Outputs)
			{
				if (pin->ID == id) return pin;
			}
		}

		return nullptr;
	}

#pragma endregion Find items


	//=============================================================================
	/// Links

#pragma region Links

	Link* NodeEditorModel::GetLinkConnectedToPin(UUID pinID)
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
			for (const auto& pin : node->Inputs)
			{
				if (pin->ID == pinID) return node;
			}

			for (const auto& pin : node->Outputs)
			{
				if (pin->ID == pinID) return node;
			}
		}

		return nullptr;
	}

	const Node* NodeEditorModel::GetNodeConnectedToPin(const UUID& pinID) const
	{
		const Pin* pin = FindPin(pinID);
		if (!pin) return nullptr;
		const Link* link = GetLinkConnectedToPin(pin->ID);
		if (!link) return nullptr;
		const Pin* otherPin = FindPin(pin->Kind == PinKind::Input ? link->StartPinID : link->EndPinID);
		if (!otherPin) return nullptr;

		return FindNode(otherPin->NodeID);
	}

	Node* NodeEditorModel::GetNodeConnectedToPin(const UUID& pinID)
	{
		const Pin* pin = FindPin(pinID);
		if (!pin) return nullptr;
		const Link* link = GetLinkConnectedToPin(pin->ID);
		if (!link) return nullptr;
		const Pin* otherPin = FindPin(pin->Kind == PinKind::Input ? link->StartPinID : link->EndPinID);
		if (!otherPin) return nullptr;

		return FindNode(otherPin->NodeID);
	}

	bool NodeEditorModel::IsPinLinked(const UUID& pinID)
	{
		return GetLinkConnectedToPin(pinID) != nullptr;
	}

	bool NodeEditorModel::IsPinLinked(const UUID& pinID) const
	{
		return GetLinkConnectedToPin(pinID) != nullptr;
	}

	std::vector<Link*> NodeEditorModel::GetAllLinksConnectedToPin(UUID pinID)
	{
		if (!pinID) return {};

		std::vector<Link*> links;

		for (auto& link : GetLinks())
		{
			if (link.StartPinID == pinID || link.EndPinID == pinID)
			{
				links.push_back(&link);
			}
		}

		return links;
	}

	std::vector<UUID> NodeEditorModel::GetAllLinkIDsConnectedToPin(UUID pinID)
	{
		if (!pinID) return {};

		std::vector<UUID> links;

		for (auto& link : GetLinks())
		{
			if (link.StartPinID == pinID || link.EndPinID == pinID)
			{
				links.push_back(link.ID);
			}
		}

		return links;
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

	void NodeEditorModel::AssignSomeDefaultValue(Pin* pin)
	{
		if (pin->Kind == PinKind::Output) return; // implementation specific

		// Reset to some sort of valid default value
		switch (pin->GetType())
		{
			case EPinType::Bool:		pin->Value = choc::value::Value(true); break;
			case EPinType::Float:	pin->Value = choc::value::Value(1.0f); break;
			case EPinType::Int:		pin->Value = choc::value::Value(0); break;
			case EPinType::Enum:		pin->Value = choc::value::Value(0); break;
			case EPinType::Object:	pin->Value = choc::value::Value(static_cast<int64_t>(0)); break;
			case EPinType::String:	pin->Value = choc::value::Value(""); break;
			default: break;
		}
	}

	NodeEditorModel::LinkQueryResult NodeEditorModel::CanCreateLink(Pin* startPin, Pin* endPin)
	{
    	if (!startPin)							   return LinkQueryResult::InvalidStartPin;
		if (!endPin)                               return LinkQueryResult::InvalidEndPin;
		if (endPin == startPin)                    return LinkQueryResult::SamePin;
		if (endPin->NodeID == startPin->NodeID)    return LinkQueryResult::SameNode;
		if (endPin->Kind == startPin->Kind)        return LinkQueryResult::IncompatiblePinKind;
		if (endPin->Storage != startPin->Storage)  return LinkQueryResult::IncompatibleStorageKind;
		if (!endPin->IsSameType(startPin))		   return LinkQueryResult::IncompatibleType;

		return LinkQueryResult::CanConnect;
	}

	void NodeEditorModel::CreateLink(const Pin* startPin, Pin* endPin)
	{
		AL_CORE_ASSERT(startPin && endPin);

		auto& links = GetLinks();

		links.emplace_back(Link(UUID(), startPin->ID, endPin->ID));
		
		// TODO: get static Types factory from CRTP type and get icon colour from it?
		links.back().Color = GetIconColor(startPin->GetType());

		// Clear pin value
		endPin->Value = choc::value::Value(); //? this is not ideal, as it clears the type as well

		OnLinkCreated(links.back().ID);
	}

	void NodeEditorModel::RemoveLink(UUID linkId)
	{
		auto& links = GetLinks();

		const auto id = std::ranges::find_if(links, [linkId](auto& link) { return link.ID == linkId; });
		if (id != links.end())
		{
			// Clear pin value
			if (auto* endPin = FindPin(id->EndPinID))
			{
				AssignSomeDefaultValue(endPin);
			}

			links.erase(id);

			OnLinkDeleted();
		}
	}

	void NodeEditorModel::RemoveLinks(const std::vector<UUID>& linkIds)
	{
		for (const auto& linkId : linkIds)
		{
			RemoveLink(linkId);
		}
	}

#pragma endregion Links


	//=============================================================================
	/// Nodes

#pragma region Nodes

	void NodeEditorModel::RemoveNode(UUID nodeId)
	{
		auto& nodes = GetNodes();

		const auto id = std::ranges::find_if(nodes, [nodeId](auto& node) { return node->ID == nodeId; });

		if (id != nodes.end())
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
				if (node->ID == id) return true;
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
        for (const auto& input : node->Inputs)
        {
            input->NodeID = node->ID;
            input->Kind = PinKind::Input;

			// clean up after deleted links
			if (input->Value.isVoid() && !IsPinLinked(input->ID))
			{
				AssignSomeDefaultValue(input);
			}
        }

        for (const auto& output : node->Outputs)
        {
            output->NodeID = node->ID;
            output->Kind = PinKind::Output;
        }
    }

    void NodeEditorModel::BuildNodes()
    {
        for (auto* node : GetNodes())
        {
	        BuildNode(node);
        }
    }

    Node* NodeEditorModel::CreateNode(const std::string& category, const std::string& typeID)
    {
        //std::string safeTypeName = choc::text::replace(typeID, " ", "_");
        //std::string safeCategory = choc::text::replace(category, " ", "_");

		if (auto* newNode = GetNodeFactory()->SpawnNode(category, typeID))
		{
			OnNodeSpawned(newNode);
			//BuildNode(&GetNodes().back());
			// std::vector of nodes migh have reallocated when resized to add new node,
			// so pointers might have been invalidated
			BuildNodes();

			OnNodeCreated();

			return GetNodes().back();
		}
		
    	return nullptr;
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