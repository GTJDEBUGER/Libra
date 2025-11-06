#pragma once
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/AABB2.hpp"
#include <vector>

//-----------------------------------------------------------------------------------------------
enum TileType {
	TILE_TYPE_UNDEFINED = -1,
	TILE_TYPE_GRASS,
	TILE_TYPE_STONE,
	TILE_TYPE_NUM
};

//-----------------------------------------------------------------------------------------------
class Tile {
public:
	Tile() = default;
	~Tile() = default;
	Tile(IntVec2 position, TileType type);

	AABB2 GetWorldMesh() const;

public:
	IntVec2  m_sizedTileCoords = IntVec2(0, 0);
	TileType m_type = TILE_TYPE_UNDEFINED;
};