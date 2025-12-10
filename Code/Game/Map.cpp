#include "Game/Map.hpp"
#include "Game/GameCommon.hpp"
#include "Game/Player.hpp"
#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Game/TileDefinition.hpp"
#include "Game/Bullet.hpp"
#include "Game/Scorpio.hpp"
#include "Game/Leo.hpp"
#include "Game/Aries.hpp"
#include "Game/Capricorn.hpp"
#include "Game/Explosions.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/SpriteDefinition.hpp"
#include "Engine/Renderer/Texture.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Core/Image.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include <vector>

//-----------------------------------------------------------------------------------------------
MapConfig::MapConfig(
	std::string name,
	std::string mapImageName,
	IntVec2     mapImageOffset,
	bool        initialPlayer,
	Vec2        birthPos,
	Vec2        endPos,
	IntVec2     dimentions,
	float       mapTileSize,
	std::string boundaryTile,
	std::string groundTile,
	std::string groundSecondTile,
	float       groundSecondTileRate,
	std::string wormTile1,
	int         wormTile1Num,
	int         wormTile1Length,
	std::string wormTile2,
	int         wormTile2Num,
	int         wormTile2Length,
	int         ariesNum,
	int         leoNum,
	int         scorpioNum,
	int         capricornNum
) :name(name),mapImageName(mapImageName), mapImageOffset(mapImageOffset), initialPlayer(initialPlayer), 
birthPos(birthPos), endPos(endPos), dimentions(dimentions), mapTileSize(mapTileSize), boundaryTile(boundaryTile),
groundTile(groundTile), groundSecondTile(groundSecondTile), groundSecondTileRate(groundSecondTileRate), 
wormTile1(wormTile1), wormTile1Num(wormTile1Num), wormTile1Length(wormTile1Length),
wormTile2(wormTile2), wormTile2Num(wormTile2Num), wormTile2Length(wormTile2Length),
ariesNum(ariesNum), leoNum(leoNum), scorpioNum(scorpioNum), capricornNum(capricornNum)
{
}

//-----------------------------------------------------------------------------------------------
std::map<std::string, MapConfig> MapConfig::s_configs;

//-----------------------------------------------------------------------------------------------
void MapConfig::InitializeMapConfigs(){
	XMLDocument doc;
	doc.LoadFile("Data/Definitions/MapDefinitions.xml");
	XMLElement* rootElement = doc.FirstChildElement();
	for (XMLElement* i = rootElement->FirstChildElement(); i != nullptr; i = i->NextSiblingElement()) {

		s_configs[ParseXmlAttribute(*i, "name", "undefineMap")] = MapConfig(
			ParseXmlAttribute(*i, "name", "undefineTile"),
			ParseXmlAttribute(*i, "mapImageName", ""),
			ParseXmlAttribute(*i, "mapImageOffset", IntVec2(0,0)),
			ParseXmlAttribute(*i, "initialPlayer", false),
			ParseXmlAttribute(*i, "birthPosition", Vec2(15.f, 15.f)),
			ParseXmlAttribute(*i, "endPosition", Vec2(285.f, 285.f)),
			ParseXmlAttribute(*i, "dimentions", IntVec2(30, 30)),
			ParseXmlAttribute(*i, "mapTileSize", 10.f),
			ParseXmlAttribute(*i, "boundaryTile", "forestWall"),
			ParseXmlAttribute(*i, "groundTile", "grassGround"),
			ParseXmlAttribute(*i, "groundSecondTile", "undefineTile"),
			ParseXmlAttribute(*i, "secondTileRate", 0.f),
			ParseXmlAttribute(*i, "worm1Tile", "stooneWall"),
			ParseXmlAttribute(*i, "worm1Num", 30),
			ParseXmlAttribute(*i, "worm1Length", 10),
			ParseXmlAttribute(*i, "worm2Tile", "undefineTile"),
			ParseXmlAttribute(*i, "worm2Num", 0),
			ParseXmlAttribute(*i, "worm2Length", 0),
			ParseXmlAttribute(*i, "ariesNum", 0),
			ParseXmlAttribute(*i, "leoNum", 0),
			ParseXmlAttribute(*i, "scorpioNum", 0),
			ParseXmlAttribute(*i, "capricornNum",0)
		);
	}
}

//-----------------------------------------------------------------------------------------------
Map::Map(Game* game, MapConfig* config) : m_game(game), m_config(config) {
	m_randomNumberGenerator = new RandomNumberGenerator();
	if (m_config->initialPlayer) {
		m_player = dynamic_cast<Player*>(SpawnNewEntity(ENTITY_TYPE_GOOD_PLAYER, m_config->birthPos, 0.f));
	}
	m_toEndDistance = new TileHeatMap(m_config->dimentions);
	m_tileSize = m_config->mapTileSize;
	SetMap();
}

Map::~Map() {
	delete m_toEndDistance;
	m_toEndDistance = nullptr;

	delete m_randomNumberGenerator;
	m_randomNumberGenerator = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Map::Update(float deltaSeconds) {
	m_game->m_worldCamera->SetOrthoView(
		m_player->m_position - Vec2(m_game->m_numTilesInViewVertically * m_tileSize * 0.5f * m_game->m_viewRatio,
			m_game->m_numTilesInViewVertically * m_tileSize * 0.5f),
		m_player->m_position + Vec2(m_game->m_numTilesInViewVertically * m_tileSize * 0.5f * m_game->m_viewRatio,
			m_game->m_numTilesInViewVertically * m_tileSize * 0.5f)
	);
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && !m_allEntities[i]->m_isGarbage)
			m_allEntities[i]->Update(deltaSeconds);
	}
	if ((m_player->m_position - m_config->endPos).GetLengthSquared() < 25.f && !m_game->m_isFadeInMap && !m_game->m_isFadeOutMap) {
		m_game->m_isFadeOutMap = true;
	}
	CollideEntitiesVsEntities();
	CollideEntitiesVsWalls();
	CollideBulletsVsOthers();
	CollectGarbageEntities();
	CollectDeadEntities();
}

//-----------------------------------------------------------------------------------------------
void Map::Render() const {
	//-------------------------------------------------------------------------------------------
	if (g_app->m_heatMapDrawIndex > 0 && m_entityListsByFaction[ENTITY_FACTION_EVIL][g_app->m_heatMapDrawIndex - 1]!=nullptr) {
		RenderHeatmap(m_entityListsByFaction[ENTITY_FACTION_EVIL][g_app->m_heatMapDrawIndex-1]->m_toTargetDistance);
	}
	else{
		std::vector<Vertex> vertsForRender;
		for (int i = 0; i < m_tiles.size(); i++) {
			AddVertexsForAABB2D(
				vertsForRender,
				m_tiles[i].GetWorldMesh(),
				m_tiles[i].m_definition->m_tintColor,
				m_tiles[i].m_definition->m_spriteUV
			);
		}
		g_engine->m_renderer->BindTexture(g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/Terrain_8x8.png"));
		g_engine->m_renderer->DrawVertexArray(static_cast<int>(vertsForRender.size()), vertsForRender.data());
	}
	
	//-------------------------------------------------------------------------------------------
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && !m_allEntities[i]->m_isGarbage)
			m_allEntities[i]->Render();
	}

	//-------------------------------------------------------------------------------------------
	RenderHealthBar();
}

//-----------------------------------------------------------------------------------------------
void Map::RenderDebugInfo() const {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && !m_allEntities[i]->m_isGarbage)
			m_allEntities[i]->RenderDebugInfo();
	}
	DrawCircle(m_config->endPos, 5.f, Rgba8(0, 0, 255, 255), 0.2f);
	DrawLine(m_player->m_position, m_config->endPos, Rgba8(0, 0, 255, 255), 0.2f);
}

//-----------------------------------------------------------------------------------------------
void Map::RenderHealthBar() const {
	std::vector<Vertex> vertsForRender;
	for (int i = 0; i < m_allEntities.size(); i++) {
		if(m_allEntities[i]==nullptr || 
		    m_allEntities[i]->m_type ==ENTITY_TYPE_EVIL_BULLET || 
			m_allEntities[i]->m_type == ENTITY_TYPE_EVIL_BOLT || 
			m_allEntities[i]->m_type == ENTITY_TYPE_EVIL_MISSILE ||
			m_allEntities[i]->m_type == ENTITY_TYPE_GOOD_BULLET ||
		    m_allEntities[i]->m_type == ENTITY_TYPE_GOOD_BOLT ||
			m_allEntities[i]->m_type == ENTITY_TYPE_GOOD_FIRE ||
			m_allEntities[i]->m_type == ENTITY_TYPE_NEUTUAL_EXPLOSION ||
			m_allEntities[i]->m_isDisable
		) continue;

		AddVertexsForAABB2D(
			vertsForRender,
			AABB2(
				m_allEntities[i]->m_position.x + m_entityHealthBarOffset.x - m_entityHealthBarDimensions.x * 0.5f,
				m_allEntities[i]->m_position.y + m_entityHealthBarOffset.y - m_entityHealthBarDimensions.y * 0.5f,
				m_allEntities[i]->m_position.x + m_entityHealthBarOffset.x + m_entityHealthBarDimensions.x * 0.5f,
				m_allEntities[i]->m_position.y + m_entityHealthBarOffset.y + m_entityHealthBarDimensions.y * 0.5f
			),
			m_entityHealthBarBackColor
		);
		AddVertexsForAABB2D(
			vertsForRender,
			AABB2(
				m_allEntities[i]->m_position.x + m_entityHealthBarOffset.x - m_entityHealthBarDimensions.x * 0.5f,
				m_allEntities[i]->m_position.y + m_entityHealthBarOffset.y - m_entityHealthBarDimensions.y * 0.5f,
				m_allEntities[i]->m_position.x + m_entityHealthBarOffset.x - m_entityHealthBarDimensions.x * 0.5f + 
					m_entityHealthBarDimensions.x * (static_cast<float>(m_allEntities[i]->m_health) / static_cast<float>(m_allEntities[i]->m_maxHealth)),
				m_allEntities[i]->m_position.y + m_entityHealthBarOffset.y + m_entityHealthBarDimensions.y * 0.5f
			),
			m_entityHealthBarFrontColor
		);
	}
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(vertsForRender.size()), vertsForRender.data());
}

//-----------------------------------------------------------------------------------------------
void Map::ResetTileAt(IntVec2 tileCoords, TileDefinition* newDef) {
	if ((tileCoords.x < 0 || tileCoords.x >= m_config->dimentions.x || tileCoords.y < 0 || tileCoords.y >= m_config->dimentions.y) ||
		(tileCoords.y * m_config->dimentions.x + tileCoords.x + 1) > m_tiles.size())
		return;

	m_tiles[tileCoords.y * m_config->dimentions.x + tileCoords.x].m_definition = newDef;
}

//-----------------------------------------------------------------------------------------------
Tile* Map::GetTileAt(IntVec2 tileCoords) {
	if ((tileCoords.x < 0 || tileCoords.x >= m_config->dimentions.x || tileCoords.y < 0 || tileCoords.y >= m_config->dimentions.y) ||
		(tileCoords.y * m_config->dimentions.x + tileCoords.x + 1) > m_tiles.size())
		return nullptr;

	return &m_tiles[tileCoords.y * m_config->dimentions.x + tileCoords.x];
}

//-----------------------------------------------------------------------------------------------
Tile* Map::GetTileAtWorldPos(Vec2 worldPos) {
	IntVec2 tileCoords = IntVec2(static_cast<int>(worldPos.x / m_tileSize), static_cast<int>(worldPos.y / m_tileSize));
	return GetTileAt(tileCoords);
}

//-----------------------------------------------------------------------------------------------
IntVec2 Map::GetRandomNoneSolidPos(bool treatWaterAsSolid) {
	IntVec2 randomTileCoords;
	while (true) {
		randomTileCoords = IntVec2(
			m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.x - 2),
			m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.y - 2)
		);
		Tile* tile = GetTileAt(randomTileCoords);
		if (tile != nullptr && 
			!IsTileSolid(randomTileCoords, treatWaterAsSolid) && 
			!IsPointInBirthOrEndRegion(tile->GetCenterWorldPosition()) &&
			!IsPointInScorpio((randomTileCoords.GetVec2() + Vec2(0.5f,0.5f)) *  m_tileSize)) {
			return randomTileCoords;
		}
	}
}

void Map::SetMap() {
	if(m_config->mapImageName.empty())
	{
		do
		{
			m_tiles.clear();
			for (int column = 0; column < m_config->dimentions.y; column++) {
				for (int row = 0; row < m_config->dimentions.x; row++) {
					if (column == 0 || row == 0 || column == m_config->dimentions.y - 1 || row == m_config->dimentions.x - 1) {
						m_tiles.push_back(
							Tile(
								IntVec2(static_cast<int>(row * m_tileSize), static_cast<int>(column * m_tileSize)),
								&TileDefinition::s_definitions[m_config->boundaryTile]
							)
						);
					}
					else {
						if (m_config->groundSecondTile != "undefineTile" && m_randomNumberGenerator->RollRandomFloatZeroToOne() < m_config->groundSecondTileRate) {
							m_tiles.push_back(
								Tile(
									IntVec2(static_cast<int>(row * m_tileSize), static_cast<int>(column * m_tileSize)),
									&TileDefinition::s_definitions[m_config->groundSecondTile]
								)
							);
						}
						else {
							m_tiles.push_back(
								Tile(
									IntVec2(static_cast<int>(row * m_tileSize), static_cast<int>(column * m_tileSize)),
									&TileDefinition::s_definitions[m_config->groundTile]
								)
							);
						}
					}
				}
			}

			for (int i = 0; i < m_config->wormTile1Num; i++) {
				IntVec2 curWormPos = IntVec2(
					m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.x - 2),
					m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.y - 2)
				);
				for (int j = 0; j < m_config->wormTile1Length; j++) {
					ResetTileAt(curWormPos, &TileDefinition::s_definitions[m_config->wormTile1]);
					float moveProbability = m_randomNumberGenerator->RollRandomFloatZeroToOne();
					if (moveProbability < 0.25f && GetTileAt(curWormPos + IntVec2(0, 1)) != nullptr && GetTileAt(curWormPos + IntVec2(0, 1))->m_definition->m_name != m_config->boundaryTile) {
						curWormPos += IntVec2(0, 1);
					}
					else if (moveProbability >= 0.25f && moveProbability < 0.5f && GetTileAt(curWormPos + IntVec2(0, -1)) != nullptr && GetTileAt(curWormPos + IntVec2(0, -1))->m_definition->m_name != m_config->boundaryTile) {
						curWormPos += IntVec2(0, -1);
					}
					else if (moveProbability >= 0.5f && moveProbability < 0.75f && GetTileAt(curWormPos + IntVec2(1, 0)) != nullptr && GetTileAt(curWormPos + IntVec2(1, 0))->m_definition->m_name != m_config->boundaryTile) {
						curWormPos += IntVec2(1, 0);
					}
					else if (moveProbability >= 0.75f && GetTileAt(curWormPos + IntVec2(-1, 0)) != nullptr && GetTileAt(curWormPos + IntVec2(-1, 0))->m_definition->m_name != m_config->boundaryTile) {
						curWormPos += IntVec2(-1, 0);
					}
				}
			}

			for (int i = 0; i < m_config->wormTile2Num; i++) {
				IntVec2 curWormPos = IntVec2(
					m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.x - 2),
					m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.y - 2)
				);
				for (int j = 0; j < m_config->wormTile2Length; j++) {
					ResetTileAt(curWormPos, &TileDefinition::s_definitions[m_config->wormTile2]);
					float moveProbability = m_randomNumberGenerator->RollRandomFloatZeroToOne();
					if (moveProbability < 0.25f && GetTileAt(curWormPos + IntVec2(0, 1))->m_definition->m_name != m_config->boundaryTile) {
						curWormPos += IntVec2(0, 1);
					}
					else if (moveProbability >= 0.25f && moveProbability < 0.5f && GetTileAt(curWormPos + IntVec2(0, -1))->m_definition->m_name != m_config->boundaryTile) {
						curWormPos += IntVec2(0, -1);
					}
					else if (moveProbability >= 0.5f && moveProbability < 0.75f && GetTileAt(curWormPos + IntVec2(1, 0))->m_definition->m_name != m_config->boundaryTile) {
						curWormPos += IntVec2(1, 0);
					}
					else if (moveProbability >= 0.75f && GetTileAt(curWormPos + IntVec2(-1, 0))->m_definition->m_name != m_config->boundaryTile) {
						curWormPos += IntVec2(-1, 0);
					}
				}
			}

			//Safe birth region
			ResetTileAt(IntVec2(1, 1), &TileDefinition::s_definitions["birthPoint"]);
			ResetTileAt(IntVec2(2, 1), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(3, 1), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(4, 1), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(5, 1), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(IntVec2(1, 2), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(2, 2), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(3, 2), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(4, 2), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(IntVec2(5, 2), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(IntVec2(1, 3), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(2, 3), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(3, 3), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(4, 3), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(IntVec2(5, 3), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(IntVec2(1, 4), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(2, 4), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(IntVec2(3, 4), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(IntVec2(4, 4), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(IntVec2(5, 4), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(IntVec2(1, 5), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(2, 5), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(3, 5), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(4, 5), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(IntVec2(5, 5), &TileDefinition::s_definitions["ceramicGround"]);

			//Safe end region
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(1, 1), &TileDefinition::s_definitions["endPoint"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(2, 1), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(3, 1), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(4, 1), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(5, 1), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(6, 1), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(1, 2), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(2, 2), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(3, 2), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(4, 2), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(5, 2), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(6, 2), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(1, 3), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(2, 3), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(3, 3), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(4, 3), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(5, 3), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(6, 3), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(1, 4), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(2, 4), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(3, 4), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(4, 4), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(5, 4), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(6, 4), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(1, 5), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(2, 5), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(3, 5), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(4, 5), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(5, 5), &TileDefinition::s_definitions[m_config->wormTile1]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(6, 5), &TileDefinition::s_definitions["ceramicGround"]);

			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(1, 6), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(2, 6), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(3, 6), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(4, 6), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(5, 6), &TileDefinition::s_definitions["ceramicGround"]);
			ResetTileAt(m_config->dimentions - IntVec2(1, 1) - IntVec2(6, 6), &TileDefinition::s_definitions["ceramicGround"]);

			PopulateDijkstraMap(*m_toEndDistance, (m_config->birthPos / m_tileSize).GetIntVec2(), 999.f);
		} while (m_toEndDistance->GetValueAt((m_config->endPos / m_tileSize).GetIntVec2()) == 999.f);

		for (int colume = 1; colume < m_toEndDistance->m_dimentions.y - 1; colume++) {
			for (int row = 1; row < m_toEndDistance->m_dimentions.x - 1; row++) {
				if (m_toEndDistance->GetValueAt(IntVec2(row, colume)) == 999.f) {
					int arroundWorm1Num = 0;
					int arroundWorm2Num = 0;
					if (GetTileAt(IntVec2(row, colume + 1))->m_definition->m_name == m_config->wormTile1)
						arroundWorm1Num++;
					else if (GetTileAt(IntVec2(row, colume + 1))->m_definition->m_name == m_config->wormTile2)
						arroundWorm2Num++;

					if (GetTileAt(IntVec2(row, colume - 1))->m_definition->m_name == m_config->wormTile1)
						arroundWorm1Num++;
					else if (GetTileAt(IntVec2(row, colume - 1))->m_definition->m_name == m_config->wormTile2)
						arroundWorm2Num++;

					if (GetTileAt(IntVec2(row + 1, colume))->m_definition->m_name == m_config->wormTile1)
						arroundWorm1Num++;
					else if (GetTileAt(IntVec2(row + 1, colume))->m_definition->m_name == m_config->wormTile2)
						arroundWorm2Num++;

					if (GetTileAt(IntVec2(row - 1, colume))->m_definition->m_name == m_config->wormTile1)
						arroundWorm1Num++;
					else if (GetTileAt(IntVec2(row - 1, colume))->m_definition->m_name == m_config->wormTile2)
						arroundWorm2Num++;

					ResetTileAt(IntVec2(row, colume),
						&TileDefinition::s_definitions[arroundWorm1Num > arroundWorm2Num ? m_config->wormTile1 : m_config->wormTile2]);
				}
			}
		}
	}
	else {
		Image mapImage(Stringf("Data/Maps/%s.png", m_config->mapImageName.data()).data());
		for (int column = 0; column < m_config->dimentions.y; column++) {
			for (int row = 0; row < m_config->dimentions.x; row++) {
				Rgba8 texelColor = mapImage.GetTexelColor(IntVec2(row,column));
				TileDefinition* lookUpTileDef = nullptr;
				for (auto tileDef = TileDefinition::s_definitions.begin(); tileDef != TileDefinition::s_definitions.end(); tileDef++) {
					if (texelColor.r == tileDef->second.m_lookUpColor.r &&
						texelColor.g == tileDef->second.m_lookUpColor.g &&
						texelColor.b == tileDef->second.m_lookUpColor.b) {
						if (m_randomNumberGenerator->RollRandomIntInRange(0, 254) < tileDef->second.m_lookUpColor.a) {
							lookUpTileDef = &tileDef->second;
							break;
						}
					}
				}
				GUARANTEE_OR_DIE(lookUpTileDef!=nullptr, Stringf("Look up color (%d,%d,%d) not exist in tile definitions", texelColor.r,texelColor.g,texelColor.b));
				m_tiles.push_back(
					Tile(
						IntVec2(static_cast<int>(row* m_tileSize), static_cast<int>(column* m_tileSize)),
						lookUpTileDef
					)
				);
			}
		}
	}
	//Set enemies
	for (int i = 0; i < m_config->scorpioNum; i++) {
		while (true) {
			IntVec2 randomTileCoords = IntVec2(
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.x - 2),
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.y - 2)
			);
			Tile* tile = GetTileAt(randomTileCoords);
			if (tile != nullptr && !IsTileSolid(randomTileCoords) && !IsPointInScorpio(tile->GetCenterWorldPosition()) && !IsPointInBirthOrEndRegion(tile->GetCenterWorldPosition())) {
				SpawnNewEntity(ENTITY_TYPE_EVIL_SCORPIO, tile->GetCenterWorldPosition(), m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f));
				break;
			}
		}
	}

	for (int i = 0; i < m_config->ariesNum; i++) {
		while (true) {
			IntVec2 randomTileCoords = IntVec2(
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.x - 2),
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.y - 2)
			);
			Tile* tile = GetTileAt(randomTileCoords);
			if (tile != nullptr && !IsTileSolid(randomTileCoords) && !IsPointInScorpio(tile->GetCenterWorldPosition()) && !IsPointInBirthOrEndRegion(tile->GetCenterWorldPosition())) {
				SpawnNewEntity(ENTITY_TYPE_EVIL_ARIES, tile->GetCenterWorldPosition(), m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f));
				break;
			}
		}
	}

	for (int i = 0; i < m_config->leoNum; i++) {
		while (true) {
			IntVec2 randomTileCoords = IntVec2(
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.x - 2),
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.y - 2)
			);
			Tile* tile = GetTileAt(randomTileCoords);
			if (tile != nullptr && !IsTileSolid(randomTileCoords) && !IsPointInScorpio(tile->GetCenterWorldPosition()) && !IsPointInBirthOrEndRegion(tile->GetCenterWorldPosition())) {
				SpawnNewEntity(ENTITY_TYPE_EVIL_LEO, tile->GetCenterWorldPosition(), m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f));
				break;
			}
		}
	}

	for (int i = 0; i < m_config->capricornNum; i++) {
		while (true) {
			IntVec2 randomTileCoords = IntVec2(
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.x - 2),
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config->dimentions.y - 2)
			);
			Tile* tile = GetTileAt(randomTileCoords);
			if (tile != nullptr && !IsTileSolid(randomTileCoords, false) && !IsPointInScorpio(tile->GetCenterWorldPosition()) && !IsPointInBirthOrEndRegion(tile->GetCenterWorldPosition())) {
				SpawnNewEntity(ENTITY_TYPE_EVIL_CAPRICORN, tile->GetCenterWorldPosition(), m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f));
				break;
			}
		}
	}
}//-----------------------------------------------------------------------------------------------
Entity* Map::SpawnNewEntity(EntityType type, Vec2 const& position, float orientation, Entity* trackTarget, float duration, float scale) {
	Entity* newEntity = nullptr;
	switch (type)
	{
	case ENTITY_TYPE_GOOD_PLAYER:
		newEntity = new Player(position, orientation, this);
		break;
	case ENTITY_TYPE_EVIL_SCORPIO:
		newEntity = new Scorpio(position, orientation, this);
		break;
	case ENTITY_TYPE_EVIL_LEO:
		newEntity = new Leo(position, orientation, this);
		break;
	case ENTITY_TYPE_EVIL_ARIES:
		newEntity = new Aries(position, orientation, this);
		break;
	case ENTITY_TYPE_EVIL_CAPRICORN:
		newEntity = new Capricorn(position, orientation, this);
		break;
	case ENTITY_TYPE_GOOD_BULLET:
		newEntity = new Bullet(position, orientation, this, ENTITY_TYPE_GOOD_BULLET);
		break;
	case ENTITY_TYPE_EVIL_BULLET:
		newEntity = new Bullet(position, orientation, this, ENTITY_TYPE_EVIL_BULLET);
		break;
	case ENTITY_TYPE_GOOD_BOLT:
		newEntity = new Bullet(position, orientation, this, ENTITY_TYPE_GOOD_BOLT);
		break;
	case ENTITY_TYPE_EVIL_BOLT:
		newEntity = new Bullet(position, orientation, this, ENTITY_TYPE_EVIL_BOLT);
		break;
	case ENTITY_TYPE_EVIL_MISSILE:
		newEntity = new Bullet(position, orientation, this, ENTITY_TYPE_EVIL_MISSILE, trackTarget);
		break;
	case ENTITY_TYPE_GOOD_FIRE:
		newEntity = new Bullet(position, orientation, this, ENTITY_TYPE_GOOD_FIRE, trackTarget);
		break;
	case ENTITY_TYPE_NEUTUAL_EXPLOSION:
		newEntity = new Explosions(position, orientation, this, duration, scale);
		break;
	default:
		break;
	}
	if(newEntity != nullptr) {
		AddEntityToMap(*newEntity);
	}
	return newEntity;
}

//-----------------------------------------------------------------------------------------------
void Map::AddEntityToMap(Entity& entity) {
	entity.m_map = this;
	bool isEmptySlotFound = false;
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] == nullptr) {
			isEmptySlotFound = true;
			m_allEntities[i] = &entity;
			break;
		}
	}
	if(!isEmptySlotFound)
		m_allEntities.push_back(&entity);

	isEmptySlotFound = false;
	for (int i = 0; i < m_entityListsByType[entity.m_type].size(); i++) {
		if (m_entityListsByType[entity.m_type][i] == nullptr) {
			isEmptySlotFound = true;
			m_entityListsByType[entity.m_type][i] = &entity;
			break;
		}
	}
	if(!isEmptySlotFound)
		m_entityListsByType[entity.m_type].push_back(&entity);

	isEmptySlotFound = false;
	for (int i = 0; i < m_entityListsByFaction[entity.m_faction].size(); i++) {
		if (m_entityListsByFaction[entity.m_faction][i] == nullptr) {
			isEmptySlotFound = true;
			m_entityListsByFaction[entity.m_faction][i] = &entity;
			break;
		}
	}
	if (!isEmptySlotFound)
		m_entityListsByFaction[entity.m_faction].push_back(&entity);
}

//-----------------------------------------------------------------------------------------------
void Map::RemoveEntityFromMap(Entity& entity) {
	entity.m_map = nullptr;
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] == &entity) {
			m_allEntities[i] = nullptr;
			break;
		}
	}
	for (int i = 0; i < m_entityListsByType[entity.m_type].size(); i++) {
		if (m_entityListsByType[entity.m_type][i] == &entity) {
			m_entityListsByType[entity.m_type][i] = nullptr;
			break;
		}
	}
	for (int i = 0; i < m_entityListsByFaction[entity.m_faction].size(); i++) {
		if (m_entityListsByFaction[entity.m_faction][i] == &entity) {
			m_entityListsByFaction[entity.m_faction][i] = nullptr;
			break;
		}
	}
}

//-----------------------------------------------------------------------------------------------
bool Map::IsPointInSolidTile(Vec2 point) {
	IntVec2 tileCoords = IntVec2(RoundDownToInt(point.x / m_tileSize), RoundDownToInt(point.y / m_tileSize));
	Tile* tile = GetTileAt(tileCoords);
	if (tile == nullptr)
		return false;
	return TileDefinition::s_definitions[tile->m_definition->m_name].m_isSolid;
}

//-----------------------------------------------------------------------------------------------
bool Map::IsPointInReflectShield(Vec2 point, Vec2& out_hitNoraml) {
	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_ARIES].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i] == nullptr)	continue;

		if (IsPointInsideOrientedSector2D(
			point,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_orientationDegrees,
			dynamic_cast<Aries*>(m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i])->m_shieldRange,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius + 
			dynamic_cast<Aries*>(m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i])->m_shieldOffset
		)) {
			out_hitNoraml = (point - m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position).GetNormalized();
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------------------------
bool Map::IsPointInReflectShield(Vec2 point) {
	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_ARIES].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i] == nullptr)	continue;

		if (IsPointInsideOrientedSector2D(
			point,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_orientationDegrees,
			dynamic_cast<Aries*>(m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i])->m_shieldRange,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius +
			dynamic_cast<Aries*>(m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i])->m_shieldOffset
		)) {
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------------------------
bool Map::IsPointInScorpio(Vec2 point) {
	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][i] == nullptr)	continue;

		if (IsPointInsideDisc2D(
			point,
			m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][i]->m_position,
			m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][i]->m_physicsRadius)
			) {
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------------------------
bool Map::PushPointOutOfReflectShield(Vec2& point) {
	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_ARIES].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i] == nullptr)	continue;
		if (IsPointInsideOrientedSector2D(
			point,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_orientationDegrees,
			dynamic_cast<Aries*>(m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i])->m_shieldRange,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius +
			dynamic_cast<Aries*>(m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i])->m_shieldOffset
		)) {
			Vec2 pushDirection = (point - m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position).GetNormalized();
			point = m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position +
				pushDirection * (m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius + 
				dynamic_cast<Aries*>(m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i])->m_shieldOffset);
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------------------------
bool Map::IsPointInBirthOrEndRegion(Vec2 point) {
	IntVec2 tileCoords = IntVec2(RoundDownToInt(point.x / m_tileSize), RoundDownToInt(point.y / m_tileSize));
	if ((tileCoords.x >= 1 && tileCoords.x <= 5 && tileCoords.y >= 1 && tileCoords.y <= 5) ||
		(tileCoords.x >= m_config->dimentions.x - 7 && tileCoords.x <= m_config->dimentions.x - 2 &&
			tileCoords.y >= m_config->dimentions.y - 7 && tileCoords.y <= m_config->dimentions.y - 2)) {
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------------------------
bool Map::IsTileSolid(IntVec2 tileCoords, bool isWaterSolid) {
	Tile* tile = GetTileAt(tileCoords);
	if (tile == nullptr)
		return true;

	return isWaterSolid ? (TileDefinition::s_definitions[tile->m_definition->m_name].m_isSolid || TileDefinition::s_definitions[tile->m_definition->m_name].m_isWater) :
						  (TileDefinition::s_definitions[tile->m_definition->m_name].m_isSolid);
}

//-----------------------------------------------------------------------------------------------
RaycastResult2D Map::RaycastVsTiles(Vec2 startPos, Vec2 forwardNormal, float maxDist, bool treatWaterAsSolid, bool treatScorpioAsSolid) {
	RaycastResult2D result;
	result.m_rayStartPos = startPos;
	result.m_rayFwdNormal = forwardNormal;
	result.m_rayMaxLength = maxDist;

	IntVec2 curTile = (startPos / m_tileSize).GetIntVec2();
	if (IsTileSolid(curTile, treatWaterAsSolid)) {
		result.m_didImpact = true;
		result.m_impactDist = 0.f;
		result.m_impactIntPos = curTile;
		result.m_impactPos = startPos;
		result.m_impactNormal = -forwardNormal;
		return result;
	}

	int stepX = (forwardNormal.x > 0) ? 1 : -1;
	int stepY = (forwardNormal.y > 0) ? 1 : -1;

	float tDeltaX = (forwardNormal.x != 0.f) ? abs(m_tileSize / forwardNormal.x) : FLT_MAX;
	float tDeltaY = (forwardNormal.y != 0.f) ? abs(m_tileSize / forwardNormal.y) : FLT_MAX;

	float nextBoundaryX = (curTile.x + (stepX > 0 ? 1.f : 0.f))*m_tileSize;
	float nextBoundaryY = (curTile.y + (stepY > 0 ? 1.f : 0.f))*m_tileSize;

	float tMaxX = (forwardNormal.x != 0.f) ? (nextBoundaryX - startPos.x) / forwardNormal.x : FLT_MAX;
	float tMaxY = (forwardNormal.y != 0.f) ? (nextBoundaryY - startPos.y) / forwardNormal.y : FLT_MAX;

	while (true) {
		if (tMaxX < tMaxY) {
			if (tMaxX > maxDist) break;
			curTile.x += stepX;
			if (IsTileSolid(curTile, treatWaterAsSolid)) {
				result.m_didImpact = true;
				result.m_impactDist = tMaxX;
				result.m_impactPos = startPos + forwardNormal * tMaxX;
				result.m_impactIntPos = curTile;
				result.m_impactNormal = (stepX > 0) ? Vec2(-1, 0) : Vec2(1, 0);
				return result;
			}

			if (treatScorpioAsSolid && IsPointInScorpio((curTile.GetVec2()+Vec2(0.5f,0.5f))*m_tileSize)) {
				result.m_didImpact = true;
				result.m_impactDist = tMaxX;
				result.m_impactPos = startPos + forwardNormal * tMaxX;
				result.m_impactIntPos = curTile;
				result.m_impactNormal = (stepX > 0) ? Vec2(-1, 0) : Vec2(1, 0);
				return result;
			}

			tMaxX += tDeltaX;
		}
		else {
			if (tMaxY > maxDist) break;
			curTile.y += stepY;
			if (IsTileSolid(curTile, treatWaterAsSolid)) {
				result.m_didImpact = true;
				result.m_impactDist = tMaxY;
				result.m_impactPos = startPos + forwardNormal * tMaxY;
				result.m_impactIntPos = curTile;
				result.m_impactNormal = (stepY > 0) ? Vec2(0, -1) : Vec2(0, 1);
				return result;
			}

			if (treatScorpioAsSolid && IsPointInScorpio((curTile.GetVec2() + Vec2(0.5f, 0.5f)) * m_tileSize)) {
				result.m_didImpact = true;
				result.m_impactDist = tMaxY;
				result.m_impactPos = startPos + forwardNormal * tMaxY;
				result.m_impactIntPos = curTile;
				result.m_impactNormal = (stepX > 0) ? Vec2(0, -1) : Vec2(0, 1);
				return result;
			}
			tMaxY += tDeltaY;
		}
	}

	result.m_didImpact = false;
	result.m_impactDist = maxDist;
	result.m_impactPos = startPos + forwardNormal * maxDist;
	result.m_impactIntPos = result.m_impactPos.GetIntVec2();
	result.m_impactNormal = Vec2(0, 0);
	return result;
}

//Simple stupid way
/*
RaycastResult2D result;
result.m_rayStartPos = startPos;
result.m_rayFwdNormal = forwardNormal;
result.m_rayMaxLength = maxDist;

Vec2 currentPos = startPos;
IntVec2 lastIntPos = IntVec2(RoundDownToInt(currentPos.x / m_tileSize), RoundDownToInt(currentPos.y / m_tileSize));
float travelDist = 0.f;
while (travelDist < maxDist) {
	if (IsPointInSolidTile(currentPos)) {
		result.m_didImpact = true;
		result.m_impactPos = currentPos;
		result.m_impactIntPos = IntVec2(RoundDownToInt(currentPos.x / m_tileSize), RoundDownToInt(currentPos.y / m_tileSize));
		result.m_impactDist = travelDist;
		result.m_impactNormal = (lastIntPos - result.m_impactIntPos).GetVec2().GetNormalized();
		return result;
	}
	lastIntPos = IntVec2(RoundDownToInt(currentPos.x / m_tileSize), RoundDownToInt(currentPos.y / m_tileSize));
	currentPos += forwardNormal * m_game->m_tileRayCastStep;
	travelDist += m_game->m_tileRayCastStep;
}

result.m_impactPos = startPos + forwardNormal*maxDist;
result.m_didImpact = false;
return result;
*/

//-----------------------------------------------------------------------------------------------
void Map::PopulateDijkstraMap(TileHeatMap& out_dijkstraMap, IntVec2 startCoords, float maxCost, bool treatWaterAsSolid, bool treatScorpioAsSolid) {
	out_dijkstraMap.SetAllValues(maxCost);
	out_dijkstraMap.SetValueAt(startCoords, 0.f);

	std::vector<IntVec2> searchQueue;
	int stackHeadIndex = 0;
	searchQueue.push_back(startCoords);

	const IntVec2 directions[4] = { IntVec2(0,1), IntVec2(0,-1), IntVec2(1,0), IntVec2(-1,0) };

	while (stackHeadIndex < searchQueue.size()) {
		IntVec2 curCheckCoords = searchQueue[stackHeadIndex++];
		float curDepth = out_dijkstraMap.GetValueAt(curCheckCoords);

		if (curDepth + 1 >= maxCost) continue;

		for (const IntVec2& dir : directions) {
			IntVec2 nextCoords = curCheckCoords + dir;
			if(nextCoords.x<0 || nextCoords.x>out_dijkstraMap.m_dimentions.x-1 ||
				nextCoords.y<0 || nextCoords.y>out_dijkstraMap.m_dimentions.y-1) continue;

			float nextDepth = curDepth + 1;

			if (out_dijkstraMap.GetValueAt(nextCoords) <= nextDepth) continue;
			if (IsTileSolid(nextCoords, treatWaterAsSolid)) continue;
			if (treatScorpioAsSolid &&
				IsPointInScorpio((nextCoords.GetVec2() + Vec2(0.5f, 0.5f)) * m_tileSize)) continue;

			out_dijkstraMap.SetValueAt(nextCoords, nextDepth);
			searchQueue.push_back(nextCoords);
		}
	}

}

//-----------------------------------------------------------------------------------------------
void Map::CollideEntitiesVsEntities() {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] == nullptr) continue;
		if (m_allEntities[i]->m_isGarbage || m_allEntities[i]->m_isDisable) continue;

		for (int j = i + 1; j < m_allEntities.size(); j++) {
			if (m_allEntities[j] == nullptr) continue;
			if (m_allEntities[j]->m_isGarbage || m_allEntities[i]->m_isDisable) continue;

			if (m_allEntities[i]->m_doesPushEntities && m_allEntities[i]->m_isPushedByEntities) {
				if (m_allEntities[j]->m_doesPushEntities && m_allEntities[j]->m_isPushedByEntities) {
					PushDiscsOutOfEachOther2D(
						m_allEntities[i]->m_position, 
						m_allEntities[i]->m_physicsRadius,
						m_allEntities[j]->m_position,
						m_allEntities[j]->m_physicsRadius
						);
				}
				else if (m_allEntities[j]->m_doesPushEntities) {
					PushDiscOutOfFixedDisc2D(
						m_allEntities[i]->m_position,
						m_allEntities[i]->m_physicsRadius,
						m_allEntities[j]->m_position,
						m_allEntities[j]->m_physicsRadius
					);
				}
				else if (m_allEntities[j]->m_isPushedByEntities) {
					PushDiscOutOfFixedDisc2D(
						m_allEntities[j]->m_position,
						m_allEntities[j]->m_physicsRadius,
						m_allEntities[i]->m_position,
						m_allEntities[i]->m_physicsRadius
					);
				}
			} 
			else if (m_allEntities[i]->m_doesPushEntities)
			{
				if (m_allEntities[j]->m_isPushedByEntities)
				{
					PushDiscOutOfFixedDisc2D(
						m_allEntities[j]->m_position,
						m_allEntities[j]->m_physicsRadius,
						m_allEntities[i]->m_position,
						m_allEntities[i]->m_physicsRadius
					);
				}
			}
			else if (m_allEntities[i]->m_isPushedByEntities)
			{
				if (m_allEntities[j]->m_doesPushEntities)
				{
					PushDiscOutOfFixedDisc2D(
						m_allEntities[i]->m_position,
						m_allEntities[i]->m_physicsRadius,
						m_allEntities[j]->m_position,
						m_allEntities[j]->m_physicsRadius
					);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Map::CollideEntitiesVsWalls() {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] == nullptr) continue;
		if (m_allEntities[i]->m_isGarbage) continue;
		if(m_allEntities[i]==m_player && m_player->m_isNoClip) continue;

		if (m_allEntities[i]->m_isPushedByWalls) {
			IntVec2 entityTileCoords = IntVec2(RoundDownToInt(m_allEntities[i]->m_position.x / m_tileSize), 
												RoundDownToInt(m_allEntities[i]->m_position.y / m_tileSize));
			Tile* nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, 0));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isSolid 
					|| (m_allEntities[i]->m_canSwim ? false : TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isWater)) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(0, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isSolid
					|| (m_allEntities[i]->m_canSwim ? false : TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isWater)) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, 0));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isSolid
					|| (m_allEntities[i]->m_canSwim ? false : TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isWater)) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(0, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isSolid
					|| (m_allEntities[i]->m_canSwim ? false : TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isWater)) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}

			nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isSolid
					|| (m_allEntities[i]->m_canSwim ? false : TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isWater)) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isSolid
					|| (m_allEntities[i]->m_canSwim ? false : TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isWater)) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isSolid
					|| (m_allEntities[i]->m_canSwim ? false : TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isWater)) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isSolid
					|| (m_allEntities[i]->m_canSwim ? false : TileDefinition::s_definitions[nearbyTile->m_definition->m_name].m_isWater)) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Map::CollideBulletsVsOthers() {
	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_GOOD_BULLET].size(); i++) {
		if(m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]==nullptr) continue;
		if(IsPointInReflectShield(m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_position) ||
			m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_isGarbage) continue;

		for (int j = 0; j < m_entityListsByFaction[ENTITY_FACTION_EVIL].size(); j++) {
			if(m_entityListsByFaction[ENTITY_FACTION_EVIL][j]==nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_physicsRadius,
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->m_position,
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->m_physicsRadius
			)) {
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_GOOD_BOLT].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i] == nullptr) continue;
		if (IsPointInReflectShield(m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_position) ||
			m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage) continue;

		for (int j = 0; j < m_entityListsByFaction[ENTITY_FACTION_EVIL].size(); j++) {
			if (m_entityListsByFaction[ENTITY_FACTION_EVIL][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_physicsRadius,
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->m_position,
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->m_physicsRadius
			)) {
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_GOOD_FIRE].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_GOOD_FIRE][i] == nullptr) continue;
		if (IsPointInReflectShield(m_entityListsByType[ENTITY_TYPE_GOOD_FIRE][i]->m_position) ||
			m_entityListsByType[ENTITY_TYPE_GOOD_FIRE][i]->m_isGarbage) continue;

		for (int j = 0; j < m_entityListsByFaction[ENTITY_FACTION_EVIL].size(); j++) {
			if (m_entityListsByFaction[ENTITY_FACTION_EVIL][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_FIRE][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_FIRE][i]->m_physicsRadius,
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->m_position,
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->m_physicsRadius
			)) {
				m_entityListsByFaction[ENTITY_FACTION_EVIL][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_FIRE][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_BULLET].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i] == nullptr) continue;
		if (m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i]->m_isGarbage) continue;

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j] == nullptr) continue;
			if (m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_isDisable) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_BOLT].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i] == nullptr) continue;
		if (m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i]->m_isGarbage) continue;

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j] == nullptr) continue;
			if (m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_isDisable) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_MISSILE].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_MISSILE][i] == nullptr) continue;
		if (m_entityListsByType[ENTITY_TYPE_EVIL_MISSILE][i]->m_isGarbage) continue;

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j] == nullptr) continue;
			if (m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_isDisable) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_EVIL_MISSILE][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_MISSILE][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_EVIL_MISSILE][i]->m_isGarbage = true;
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Map::CollectGarbageEntities() {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && m_allEntities[i]->m_isGarbage && !m_allEntities[i]->m_isDead) {
			m_allEntities[i]->Die();
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Map::CollectDeadEntities() {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && m_allEntities[i]->m_isDead) {
			Entity* entityToDelete = m_allEntities[i];
			RemoveEntityFromMap(*m_allEntities[i]);
			delete entityToDelete;
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Map::RenderHeatmap(TileHeatMap* heatMap) const {
	std::vector<Vertex> vertsForHeatMapTile;
	heatMap->AddVertsForDebugDraw(
		vertsForHeatMapTile,
		AABB2(
			Vec2(0.f, 0.f),
			Vec2(heatMap->m_dimentions.x * m_tileSize, heatMap->m_dimentions.y * m_tileSize)
		),
		FloatRange(0, static_cast<float>(sqrt(heatMap->m_dimentions.x * heatMap->m_dimentions.x +
			heatMap->m_dimentions.y * heatMap->m_dimentions.y))),
		Rgba8(255, 0, 0, 255),
		Rgba8(0, 255, 0, 255),
		999.f,
		Rgba8(0, 0, 255, 255)
	);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(vertsForHeatMapTile.size()), vertsForHeatMapTile.data());

	std::vector<Vertex> heatMapValue;
	for (int i = 0; i < heatMap->m_dimentions.x; i++) {
		for (int j = 0; j < heatMap->m_dimentions.y; j++) {
			g_defaultFont->AddVertsForText2D(
				heatMapValue,
				Vec2(i * m_tileSize, (j + 0.5f) * m_tileSize),
				0.75f,
				Stringf("%f", heatMap->GetValueAt(IntVec2(i, j)))
			);
		}
	}
	g_engine->m_renderer->BindTexture(&g_defaultFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(heatMapValue.size()), heatMapValue.data());
}

