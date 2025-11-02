#pragma once
#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Rgba8.hpp"
#include <vector>

//-----------------------------------------------------------------------------------------------
class TileDefinition {
public:
	explicit TileDefinition(AABB2 spriteUV, Rgba8 m_tintColor, bool isSolid);
public:
	static std::vector<TileDefinition> s_definitions;
	AABB2 m_spriteUV;
	Rgba8 m_tintColor;
	bool m_isSolid;
};