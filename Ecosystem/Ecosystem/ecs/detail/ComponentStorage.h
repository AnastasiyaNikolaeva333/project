#pragma once

#include "../Entity.h"
#include <cassert>
#include <memory>
#include <vector>

namespace ecs::detail
{

	class IComponentStorage
	{
	public:
		virtual ~IComponentStorage() = default;
		virtual void Remove(Entity entity) = 0;
	};

	template <typename ComponentType>
	class ComponentStorage final : public IComponentStorage
	{
	public:
		template <typename... Args>
		constexpr ComponentType& Emplace(Entity entity, Args&&... args)
		{
			assert(!Contains(entity) && "Component for this entity already exists");

			const auto entityIndex = entity.Index();
			const auto oldIndexSize = m_entityToIndex.size();

			if (entityIndex >= oldIndexSize)
			{
				m_entityToIndex.resize(entityIndex + 1);
			}

			const auto denseIndex = static_cast<DenseIndexType>(m_components.size());

			try
			{
				m_components.emplace_back(std::forward<Args>(args)...);
				m_entities.push_back(entity);
			}
			catch (...)
			{
				if (m_components.size() != denseIndex)
					m_components.pop_back();
				m_entityToIndex.resize(oldIndexSize);
				throw;
			}

			m_entityToIndex[entityIndex] = denseIndex;
			return m_components.back();
		}

		constexpr bool Contains(Entity entity) const noexcept
		{
			return FindDenseIndex(entity) != nullptr;
		}

		constexpr ComponentType* Find(Entity entity) noexcept
		{
			const auto* denseIndex = FindDenseIndex(entity);
			return denseIndex != nullptr ? &m_components[*denseIndex] : nullptr;
		}

		constexpr const ComponentType* Find(Entity entity) const noexcept
		{
			const auto* denseIndex = FindDenseIndex(entity);
			return denseIndex != nullptr ? &m_components[*denseIndex] : nullptr;
		}

		constexpr ComponentType& Get(Entity entity) noexcept
		{
			assert(Contains(entity));
			return m_components[m_entityToIndex[entity.Index()]];
		}

		constexpr const ComponentType& Get(Entity entity) const noexcept
		{
			assert(Contains(entity));
			return m_components[m_entityToIndex[entity.Index()]];
		}

		constexpr const std::vector<Entity>& Entities() const noexcept
		{
			return m_entities;
		}

		void Remove(Entity entity) override
		{
			const auto* denseIndexPtr = FindDenseIndex(entity);
			if (denseIndexPtr == nullptr)
			{
				return;
			}

			const auto denseIndex = *denseIndexPtr;
			const auto lastDenseIndex = static_cast<DenseIndexType>(m_components.size() - 1);

			if (denseIndex != lastDenseIndex)
			{
				const auto movedEntity = m_entities[lastDenseIndex];

				m_components[denseIndex] = std::move(m_components[lastDenseIndex]);
				m_entities[denseIndex] = movedEntity;
				m_entityToIndex[movedEntity.Index()] = denseIndex;
			}
			m_components.pop_back();
			m_entities.pop_back();
		}

	private:
		using DenseIndexType = Entity::IndexType;

		constexpr const DenseIndexType* FindDenseIndex(Entity entity) const noexcept
		{
			const auto entityIndex = entity.Index();
			if (entityIndex >= m_entityToIndex.size())
			{
				return nullptr;
			}

			const auto* denseIndex = &m_entityToIndex[entityIndex];
			if (*denseIndex >= m_components.size() || m_entities[*denseIndex] != entity)
			{
				return nullptr;
			}

			return denseIndex;
		}

		std::vector<Entity> m_entities;
		std::vector<ComponentType> m_components;
		std::vector<DenseIndexType> m_entityToIndex;
	};

} // namespace ecs::detail
