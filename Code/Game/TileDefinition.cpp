#include "TileDefinition.hpp"

//-----------------------------------------------------------------------------------------------
std::vector<TileDefinition> TileDefinition::s_definitions;

//-----------------------------------------------------------------------------------------------
TileDefinition::TileDefinition(AABB2 spriteUV, Rgba8 tintColor, bool isSolid)
	: m_spriteUV(spriteUV)
	, m_tintColor(tintColor)
	, m_isSolid(isSolid) {
}