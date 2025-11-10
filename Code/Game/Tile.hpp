#pragma once
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/AABB2.hpp"
#include <vector>

//-----------------------------------------------------------------------------------------------
enum TileType {
	TILE_TYPE_UNDEFINED = -1,
	TILE_TYPE_GRASS_GROUND,
	TILE_TYPE_STONE_WALL,
	TILE_TYPE_DIRT_GROUND,
	TILE_TYPE_BRICK_WALL,
	TILE_TYPE_CERAMIC_GROUND,
	TILE_TYPE_METAL_WALL,
	TILE_TYPE_BIRTH_POINT,
	TILE_TYPE_END_POINT,
	TILE_TYPE_FORREST_BOUNDARY,
	TILE_TYPE_STONE_BOUNDARY,
	TILE_TYPE_BASE_BOUNDARY,
	TILE_TYPE_NUM
};

//-----------------------------------------------------------------------------------------------
class Tile {
public:
	Tile() = default;
	~Tile() = default;
	Tile(IntVec2 position, TileType type);

	AABB2 GetWorldMesh() const;
	Vec2  GetCenterWorldPosition() const;

public:
	IntVec2  m_sizedTileCoords = IntVec2(0, 0);
	TileType m_type = TILE_TYPE_UNDEFINED;
};