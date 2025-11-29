#pragma once
#include "Game/TileDefinition.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/AABB2.hpp"
#include <vector>

//-----------------------------------------------------------------------------------------------
class Tile {
public:
	Tile() = default;
	~Tile() = default;
	Tile(IntVec2 position, TileDefinition* def);

	AABB2 GetWorldMesh() const;
	Vec2  GetCenterWorldPosition() const;

public:
	IntVec2  m_sizedTileCoords = IntVec2(0, 0);
	TileDefinition* m_definition = nullptr;
};