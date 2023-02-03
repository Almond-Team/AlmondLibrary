#pragma once

#include <optional>
#include <map>

namespace Almond
{
    //? NOT USED YET
    class Selectable
    {
        virtual void Select() = 0;
        virtual void Deselect() = 0;
        virtual void IsSelected() = 0;

    };

    template<class ValueType>
    struct TreeModel
    {
        struct Node : RefCounted
        {
            Node() = default;
            Node(const Node& other)
                : Tree(other.Tree)
                , Name(other.Name)
                , Value(other.Value)
                , Parent(other.Parent)
                , Children(other.Children)
            {
            }

<<<<<<< HEAD
            Node(TreeModel* tree) : Tree(tree) {}
            Node(TreeModel* tree, ValueType value) : Tree(tree), Value(value) {}
            Node(TreeModel* tree, ValueType value, Node* parent) : Tree(tree), Value(value), Parent(parent) {}
            Node(TreeModel* tree, std::optional<ValueType> optValue, Node* parent, const std::string& name) : Tree(tree), Name(name), Value(optValue), Parent(parent) {}
=======
            Node(TreeModel* tree) : Tree(tree)
            {}
            Node(TreeModel* tree, ValueType value) : Tree(tree), Value(value)
            {}
            Node(TreeModel* tree, ValueType value, Node* parent) : Tree(tree), Value(value), Parent(parent)
            {}
            Node(TreeModel* tree, std::optional<ValueType> optValue, Node* parent, const std::string& name) : Tree(tree), Name(name), Value(optValue), Parent(parent)
            {}
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5


            TreeModel* Tree = nullptr;
            std::string Name{};

            std::optional<ValueType> Value;

            Node* Parent = nullptr;
<<<<<<< HEAD
            //OrderedVector<Almond::Ref<Node>> Children;
=======
            //OrderedVector<Hazel::Ref<Node>> Children;
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
            std::map<std::string, Ref<Node>> Children;
        };

        Node RootNode{ this, std::nullopt, nullptr, "RootNode" };
    };

    // TODO: serialize / deserialize Tree

}