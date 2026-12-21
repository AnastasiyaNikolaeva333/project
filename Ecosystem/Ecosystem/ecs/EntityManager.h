#pragma once

#include "Entity.h"

#include <cassert>
#include <cstddef>
#include <vector>

namespace ecs
{

	class EntityManager final
	{
		constexpr static std::size_t DefaultCapacity = 1024;

	public:
		constexpr EntityManager()
		{
			m_generations.reserve(DefaultCapacity);
			m_freeIndices.reserve(DefaultCapacity);
			m_generations.push_back(0);
		}

		constexpr Entity Create()
		{
			if (!m_freeIndices.empty())
			{
				const auto index = m_freeIndices.back();
				m_freeIndices.pop_back();

				assert(index < m_generations.size());
				return Entity(index, m_generations[index]);
			}

			const auto index = static_cast<Entity::IndexType>(m_generations.size());
			m_generations.push_back(0);
			return Entity(index, 0);
		}

		constexpr void Destroy(Entity entity)
		{
			if (IsAliveUnchecked(entity))
			{
				assert(entity.Index() < m_generations.size());
				m_generations[entity.Index()]++;
				assert(m_generations[entity.Index()] != 0);
				m_freeIndices.push_back(entity.Index());
			}
		}

		constexpr void Reset() noexcept
		{
			m_generations.clear();
			assert(m_generations.capacity() > 0);
			m_generations.push_back(0);
			m_freeIndices.clear();
		}

		constexpr bool IsAliveUnchecked(Entity entity) const noexcept
		{
			assert((!entity || (entity.Index() < m_generations.size())) && "Entity index is out of bounds");
			return entity && (m_generations[entity.Index()] == entity.Generation());
		}

	private:
		std::vector<Entity::IndexType> m_freeIndices;
		std::vector<Entity::GenerationType> m_generations;
	};

} // namespace ecs
