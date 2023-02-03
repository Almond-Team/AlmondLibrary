#pragma once

#include <glm/glm.hpp>
#include <ranges>
#include "Scene.h"
#include "Components.h"


namespace Almond
{
	class Entity
	{
	public:
		Entity() = default;
		Entity(entt::entity handle, Scene* scene)
			: m_EntityHandle(handle), m_Scene(scene) {}

		~Entity() = default;

		template<typename T, typename... Args>
		T& AddComponent(Args&&... args)
		{
			AL_CORE_ASSERT(!HasComponent<T>(), "Entity already has component!");
			return m_Scene->m_Registry.emplace<T>(m_EntityHandle, std::forward<Args>(args)...);
		}

		template<typename T>
		T& GetComponent()
		{
			AL_CORE_ASSERT(HasComponent<T>(), "Entity doesn't have component!");
			return m_Scene->m_Registry.get<T>(m_EntityHandle);
		}

		template<typename T>
		[[nodiscard]] const T& GetComponent() const
		{
			AL_CORE_ASSERT(HasComponent<T>(), "Entity doesn't have component!");
			return m_Scene->m_Registry.get<T>(m_EntityHandle);
		}

		template<typename... T>
		bool HasComponent()
		{
			return m_Scene->m_Registry.all_of<T...>(m_EntityHandle);
		}

		template<typename... T>
		[[nodiscard]] bool HasComponent() const
		{
			return m_Scene->m_Registry.all_of<T...>(m_EntityHandle);
		}

		template<typename...T>
		bool HasAny()
		{
			return m_Scene->m_Registry.any_of<T...>(m_EntityHandle);
		}

		template<typename...T>
		[[nodiscard]] bool HasAny() const
		{
			return m_Scene->m_Registry.any_of<T...>(m_EntityHandle);
		}

		template<typename T>
		void RemoveComponent()
		{
			AL_CORE_ASSERT(HasComponent<T>(), "Entity doesn't have component!");
			m_Scene->m_Registry.remove<T>(m_EntityHandle);
		}

		template<typename T>
		void RemoveComponentIfExists()
		{
			m_Scene->m_Registry.remove<T>(m_EntityHandle);
		}

		TransformComponent& Transform() { return m_Scene->m_Registry.get<TransformComponent>(m_EntityHandle); }
		[[nodiscard]] const glm::mat4& Transform() const { return m_Scene->m_Registry.get<TransformComponent>(m_EntityHandle).GetTransform(); }

		std::string& Name() { return HasComponent<TagComponent>() ? GetComponent<TagComponent>().Tag : NoName; }
		[[nodiscard]] const std::string& Name() const { return HasComponent<TagComponent>() ? GetComponent<TagComponent>().Tag : NoName; }

		operator uint32_t () const { return static_cast<uint32_t>(m_EntityHandle); }
		operator entt::entity () const { return m_EntityHandle; }
		operator bool () const { return (m_EntityHandle != entt::null) && m_Scene; }

		bool operator==(const Entity& other) const
		{
			return m_EntityHandle == other.m_EntityHandle && m_Scene == other.m_Scene;
		}

		bool operator!=(const Entity& other) const
		{
			return !(*this == other);
		}

		[[nodiscard]] Entity GetParent() const
		{
			return m_Scene->TryGetEntityWithUUID(GetParentUUID());
		}

		void SetParent(Entity parent)
		{
			Entity currentParent = GetParent();
			if (currentParent == parent) return;

			// If changing parent, remove child from existing parent
			if (currentParent)
			{
				currentParent.RemoveChild(*this);
			}

			// Setting to null is okay
			SetParentUUID(parent.GetUUID());

			if (parent)
			{
				auto& parentChildren = parent.Children();
				const UUID uuid = GetUUID();
				if (std::ranges::find(parentChildren, uuid) == parentChildren.end())
				{
					parentChildren.emplace_back(GetUUID());
				}
			}
		}

		void SetParentUUID(const UUID& parent) { GetComponent<RelationshipComponent>().ParentHandle = parent; }
		[[nodiscard]] UUID GetParentUUID() const { return GetComponent<RelationshipComponent>().ParentHandle; }
		std::vector<UUID>& Children() { return GetComponent<RelationshipComponent>().Children; }
		[[nodiscard]] const std::vector<UUID>& Children() const { return GetComponent<RelationshipComponent>().Children; }

		bool RemoveChild(Entity child)
		{
			const UUID childId = child.GetUUID();
			std::vector<UUID>& children = Children();
			if (const auto it = std::ranges::find(children, childId); it != children.end())
			{
				children.erase(it);
				return true;
			}

			return false;
		}

		[[nodiscard]] bool IsAncestorOf(Entity entity) const
		{
			const auto& children = Children();

			if (children.empty()) return false;

			for (UUID child : children)
			{
				if (child == entity.GetUUID()) return true;
			}

			return std::ranges::any_of(children, [&](const auto& child)
			{
				if (m_Scene->GetEntityWithUUID(child).IsAncestorOf(entity)) return true;
				return false;
			});
		}

		[[nodiscard]] bool IsDescendantOf(Entity entity) const { return entity.IsAncestorOf(*this); }

		[[nodiscard]] UUID GetUUID() const { return GetComponent<IDComponent>().ID; }
		[[nodiscard]] UUID GetSceneUUID() const { return m_Scene->GetUUID(); }
		
	private:
		Entity(const std::string& name);
		
	private:
		entt::entity m_EntityHandle{ entt::null };
		Scene* m_Scene = nullptr;

		inline static std::string NoName = "Unnamed";

		friend class Scene;
		friend class SceneSerializer;
	};
<<<<<<< HEAD

	// definitely here because the compiler doesn't see this function in Scene.cpp
	template<typename TComponent>
	void Scene::CopyComponentFromScene(Entity dst, Ref<Scene> dstScene, Entity src, Ref<Scene> srcScene)
	{
		srcScene->CopyComponentIfExists<TComponent>(static_cast<entt::entity>(dst), dstScene->m_Registry, static_cast<entt::entity>(src));
	}
=======
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
}
