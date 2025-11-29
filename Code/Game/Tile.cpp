#include "Game/Tile.hpp"
#include "Game/GameCommon.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Core/EngineCommon.hpp"

//-----------------------------------------------------------------------------------------------
Tile::Tile(IntVec2 position, TileDefinition* def) :
	m_sizedTileCoords(position),
	m_definition(def) {
}

//-----------------------------------------------------------------------------------------------
AABB2 Tile::GetWorldMesh() const {
	float tileSize = g_gameConfigBlackboard.GetValue("tileSize", 1.f);
	return  AABB2(
		Vec2(static_cast<float>(m_sizedTileCoords.x), static_cast<float>(m_sizedTileCoords.y)),
		Vec2(static_cast<float>(m_sizedTileCoords.x), static_cast<float>(m_sizedTileCoords.y)) + Vec2(tileSize, tileSize)
	);
}

//-----------------------------------------------------------------------------------------------
Vec2 Tile::GetCenterWorldPosition() const {
	float tileSize = g_gameConfigBlackboard.GetValue("tileSize", 1.f);
	return Vec2(
		static_cast<float>(m_sizedTileCoords.x) + (tileSize * 0.5f),
		static_cast<float>(m_sizedTileCoords.y) + (tileSize * 0.5f)
	);
}