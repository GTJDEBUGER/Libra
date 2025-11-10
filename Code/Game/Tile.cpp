#include "Game/Tile.hpp"
#include "Game/GameCommon.hpp"
#include "Engine/Core/VertexUtils.hpp"

//-----------------------------------------------------------------------------------------------
Tile::Tile(IntVec2 position, TileType type) :
	m_sizedTileCoords(position),
	m_type(type) {
}

//-----------------------------------------------------------------------------------------------
AABB2 Tile::GetWorldMesh() const {
	return  AABB2(
		Vec2(static_cast<float>(m_sizedTileCoords.x), static_cast<float>(m_sizedTileCoords.y)),
		Vec2(static_cast<float>(m_sizedTileCoords.x), static_cast<float>(m_sizedTileCoords.y)) + Vec2(TILE_SIZE, TILE_SIZE)
	);
}

//-----------------------------------------------------------------------------------------------
Vec2 Tile::GetCenterWorldPosition() const {
	return Vec2(
		static_cast<float>(m_sizedTileCoords.x) + (TILE_SIZE * 0.5f),
		static_cast<float>(m_sizedTileCoords.y) + (TILE_SIZE * 0.5f)
	);
}