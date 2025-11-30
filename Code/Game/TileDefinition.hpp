#pragma once
#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include <string>
#include <map>

//-----------------------------------------------------------------------------------------------
class TileDefinition {
public:
	TileDefinition() = default;
	~TileDefinition() = default;
	explicit TileDefinition(std::string name, AABB2 spriteUV, Rgba8 tintColor, bool isSolid, bool isWater = false, Rgba8 lookUpColor = Rgba8(0,0,0,0));
	static void InitializeTileDefs();

public:
	static std::map<std::string, TileDefinition> s_definitions;
	AABB2 m_spriteUV = AABB2(0.f,0.f,1.f,1.f);
	Rgba8 m_tintColor = Rgba8(255, 255, 255, 255);
	bool m_isSolid = false;
	bool m_isWater = false;
	std::string m_name = "undefineTile";
	Rgba8 m_lookUpColor = Rgba8(0, 0, 0, 0);
};