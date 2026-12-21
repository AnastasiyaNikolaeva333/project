#pragma once

#include <boost/container_hash/hash.hpp>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace ecs
{

	class Entity final
	{
	public:
		using IndexType = std::uint32_t;
		using GenerationType = std::uint32_t;

		constexpr Entity() = default;

		constexpr static Entity Null() noexcept
		{
			return Entity{};
		}

		constexpr IndexType Index() const noexcept { return m_index; }
		constexpr GenerationType Generation() const noexcept { return m_generation; }

		constexpr explicit operator bool() const noexcept
		{
			return m_index != 0;
		}

	private:
		friend class EntityManager;

		constexpr Entity(IndexType index, GenerationType generation) noexcept
			: m_index(index)
			, m_generation(generation)
		{
		}

		IndexType m_index = 0;
		GenerationType m_generation = 0;
	};

	constexpr auto operator<=>(const Entity& lhs, const Entity& rhs) noexcept
	{
		if (auto cmp = lhs.Index() <=> rhs.Index(); cmp != 0)
			return cmp;
		return lhs.Generation() <=> rhs.Generation();
	}

	constexpr bool operator==(const Entity& lhs, const Entity& rhs) noexcept
	{
		return lhs.Index() == rhs.Index() && lhs.Generation() == rhs.Generation();
	}

	inline std::size_t HashValue(const Entity& e) noexcept
	{
		std::size_t seed = 0;
		boost::hash_combine(seed, e.Index());
		boost::hash_combine(seed, e.Generation());
		return seed;
	}

	inline std::size_t hash_value(const Entity& e) noexcept
	{
		return HashValue(e);
	}

} // namespace ecs

template <>
struct std::hash<ecs::Entity>
{
	std::size_t operator()(const ecs::Entity& e) const noexcept
	{
		return ecs::HashValue(e);
	}
};
