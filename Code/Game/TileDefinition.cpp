#include "Game/TileDefinition.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Texture.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Core/NamedStrings.hpp"

//-----------------------------------------------------------------------------------------------
std::map<std::string, TileDefinition> TileDefinition::s_definitions;

//-----------------------------------------------------------------------------------------------
TileDefinition::TileDefinition(std::string name, AABB2 spriteUV, Rgba8 tintColor, bool isSolid, bool isWater, Rgba8 lookUpColor)
	: m_name(name)
	, m_spriteUV(spriteUV)
	, m_tintColor(tintColor)
	, m_isSolid(isSolid) 
	, m_isWater(isWater)
	, m_lookUpColor(lookUpColor){
}

//-----------------------------------------------------------------------------------------------
void TileDefinition::InitializeTileDefs() {
	Texture* m_tileTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/Terrain_8x8.png");
	SpriteSheet m_tileSpriteSheet(*m_tileTexture, IntVec2(8, 8));

	XmlDocument doc;
	doc.LoadFile("Data/Definitions/TileDefinitions.xml");
	XmlElement* rootElement = doc.FirstChildElement();
	for (XmlElement* i = rootElement->FirstChildElement(); i != nullptr; i = i->NextSiblingElement()) {
		IntVec2 tileSpriteCoords = ParseXmlAttribute(*i, "spriteCoords", IntVec2(0,0));
		int tileSpriteIndex = tileSpriteCoords.x + tileSpriteCoords.y * 8;

		s_definitions[ParseXmlAttribute(*i, "name", "undefineTile")] = TileDefinition(
			ParseXmlAttribute(*i, "name", "undefineTile"),
			m_tileSpriteSheet.GetSpriteUVs(tileSpriteIndex),
			ParseXmlAttribute(*i, "tint", Rgba8(255, 0, 255)),
			ParseXmlAttribute(*i, "isSolid", false),
			ParseXmlAttribute(*i, "isWater", false),
			ParseXmlAttribute(*i, "lookUpColor", Rgba8(0,0,0))
		);
	}
}