#include "TileDefinition.hpp"

//-----------------------------------------------------------------------------------------------
TileDefinition TileDefinition::s_definitions[TILE_TYPE_NUM];

//-----------------------------------------------------------------------------------------------
TileDefinition::TileDefinition(AABB2 spriteUV, Rgba8 tintColor, bool isSolid)
	: m_spriteUV(spriteUV)
	, m_tintColor(tintColor)
	, m_isSolid(isSolid) {
}