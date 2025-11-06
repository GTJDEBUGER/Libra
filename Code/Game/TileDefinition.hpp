#pragma once
#include "Game/Tile.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Rgba8.hpp"

//-----------------------------------------------------------------------------------------------
class TileDefinition {
public:
	TileDefinition() = default;
	~TileDefinition() = default;
	explicit TileDefinition(AABB2 spriteUV, Rgba8 m_tintColor, bool isSolid);
public:
	static TileDefinition s_definitions[TILE_TYPE_NUM];
	AABB2 m_spriteUV = AABB2(0.f,0.f,1.f,1.f);
	Rgba8 m_tintColor = Rgba8(255, 255, 255, 255);
	bool m_isSolid = false;
};