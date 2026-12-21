#include "SpatialGrid.h"

#include "Components.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace sim
{

SpatialGrid::SpatialGrid(float worldWidth, float worldHeight, float cellSize)
	: m_worldWidth(worldWidth)
	, m_worldHeight(worldHeight)
	, m_cellSize(cellSize)
	, m_cols(static_cast<std::size_t>(std::ceil(worldWidth / cellSize)))
	, m_rows(static_cast<std::size_t>(std::ceil(worldHeight / cellSize)))
{
	assert(cellSize > 0.0f);
	assert(worldWidth > 0.0f);
	assert(worldHeight > 0.0f);
	assert(m_cols > 0 && m_rows > 0);

	m_cells.resize(m_cols * m_rows);
}

void SpatialGrid::Clear()
{
	for (auto& cell : m_cells)
	{
		cell.clear();
	}
}

void SpatialGrid::Rebuild(ecs::Registry& registry)
{
	Clear();

	registry.Each<Position>([this](ecs::Entity entity, const Position& pos) {
		const auto idx = CellIndex(pos.x, pos.y);
		m_cells[idx].push_back(entity);
	});
}

void SpatialGrid::QueryCandidatesInto(float x, float y, float radius, std::vector<ecs::Entity>& outCandidates) const
{
	outCandidates.clear();

	const auto minCx = static_cast<std::size_t>(
		std::max(0.0f, std::floor((x - radius) / m_cellSize)));
	const auto maxCx = static_cast<std::size_t>(
		std::min(static_cast<float>(m_cols - 1), std::floor((x + radius) / m_cellSize)));
	const auto minCy = static_cast<std::size_t>(
		std::max(0.0f, std::floor((y - radius) / m_cellSize)));
	const auto maxCy = static_cast<std::size_t>(
		std::min(static_cast<float>(m_rows - 1), std::floor((y + radius) / m_cellSize)));

	std::size_t totalCount = 0;
	for (auto cy = minCy; cy <= maxCy; ++cy)
	{
		for (auto cx = minCx; cx <= maxCx; ++cx)
		{
			totalCount += m_cells[cy * m_cols + cx].size();
		}
	}
	outCandidates.reserve(totalCount);

	for (auto cy = minCy; cy <= maxCy; ++cy)
	{
		for (auto cx = minCx; cx <= maxCx; ++cx)
		{
			const auto& cell = m_cells[cy * m_cols + cx];
			outCandidates.insert(outCandidates.end(), cell.begin(), cell.end());
		}
	}
}

std::vector<ecs::Entity> SpatialGrid::QueryCandidates(float x, float y, float radius) const
{
	std::vector<ecs::Entity> result;
	QueryCandidatesInto(x, y, radius, result);
	return result;
}

std::size_t SpatialGrid::CellIndex(float x, float y) const
{
	const auto cx = std::clamp(x, 0.0f, m_worldWidth - 0.0001f);
	const auto cy = std::clamp(y, 0.0f, m_worldHeight - 0.0001f);

	const auto col = static_cast<std::size_t>(cx / m_cellSize);
	const auto row = static_cast<std::size_t>(cy / m_cellSize);

	const auto safeCol = std::min(col, m_cols - 1);
	const auto safeRow = std::min(row, m_rows - 1);

	return safeRow * m_cols + safeCol;
}

} // namespace sim
