#include "Game/Tile.hpp"
#include "Game/GameCommon.hpp"
#include "Engine/Core/VertexUtils.hpp"

//-----------------------------------------------------------------------------------------------
Tile::Tile(IntVec2 position, TileType type) :
	m_sizedTileCoords(position),
	m_type(type) {
	m_tileMesh = AABB2(
		Vec2(static_cast<float>(m_sizedTileCoords.x), static_cast<float>(m_sizedTileCoords.y)),
		Vec2(static_cast<float>(m_sizedTileCoords.x), static_cast<float>(m_sizedTileCoords.y)) + Vec2(TILE_SIZE, TILE_SIZE)
	);
}