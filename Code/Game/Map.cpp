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
#include <vector>

//-----------------------------------------------------------------------------------------------
MapConfig::MapConfig(
	bool     initialPlayer,
	Vec2     birthPos,
	Vec2     endPos,
	IntVec2  dimentions,
	TileType boundaryTile,
	TileType groundTile,
	TileType groundSecondTile,
	float    groundSecondTileRate,
	TileType wallTile,
	float    wallRate,
	int      ariesNum,
	int      leoNum,
	int      scorpioNum
) :initialPlayer(initialPlayer), birthPos(birthPos), endPos(endPos), dimentions(dimentions), 
boundaryTile(boundaryTile), groundTile(groundTile), groundSecondTile(groundSecondTile),
groundSecondTileRate(groundSecondTileRate), wallTile(wallTile), wallRate(wallRate),
ariesNum(ariesNum), leoNum(leoNum), scorpioNum(scorpioNum)
{
}

//-----------------------------------------------------------------------------------------------
Map::Map(Game* game, MapConfig config) : m_game(game), m_config(config) {
	m_randomNumberGenerator = new RandomNumberGenerator();
	if (m_config.initialPlayer) {
		m_player = dynamic_cast<Player*>(SpawnNewEntity(ENTITY_TYPE_GOOD_PLAYER, m_config.birthPos, 0.f));
	}
	SetMap();
}

Map::~Map() {

	delete m_randomNumberGenerator;
	m_randomNumberGenerator = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Map::Update(float deltaSeconds) {
	g_app->m_game->m_worldCamera->SetOrthoView(
		m_player->m_position - Vec2(m_game->m_numTilesInViewVertically * TILE_SIZE * 0.5f * VIEW_RATIO, m_game->m_numTilesInViewVertically * TILE_SIZE * 0.5f),
		m_player->m_position + Vec2(m_game->m_numTilesInViewVertically * TILE_SIZE * 0.5f * VIEW_RATIO, m_game->m_numTilesInViewVertically * TILE_SIZE * 0.5f)
	);
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && !m_allEntities[i]->m_isGarbage)
			m_allEntities[i]->Update(deltaSeconds);
	}
	if ((m_player->m_position - m_config.endPos).GetLengthSquared() < 25.f) {
		m_game->LoadNextMap();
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
	std::vector<Vertex> vertsForRender;
	for (int i = 0; i < m_tiles.size(); i++) {
		AddVertexsForAABB2D(
			vertsForRender, 
			m_tiles[i].GetWorldMesh(), 
			TileDefinition::s_definitions[m_tiles[i].m_type].m_tintColor, 
			TileDefinition::s_definitions[m_tiles[i].m_type].m_spriteUV
		);
	}
	g_engine->m_renderer->BindTexture(g_app->m_tileTexture);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(vertsForRender.size()), vertsForRender.data());

	//-------------------------------------------------------------------------------------------
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && !m_allEntities[i]->m_isGarbage)
			m_allEntities[i]->Render();
	}
}

//-----------------------------------------------------------------------------------------------
void Map::RenderDebugInfo() const {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && !m_allEntities[i]->m_isGarbage)
			m_allEntities[i]->RenderDebugInfo();
	}
	DrawCircle(m_config.endPos, 5.f, Rgba8(0, 0, 255, 255), 0.2f);
	DrawLine(m_player->m_position, m_config.endPos, Rgba8(0, 0, 255, 255), 0.2f);
}

//-----------------------------------------------------------------------------------------------
void Map::ResetTileAt(IntVec2 tileCoords, TileType newType) {
	if ((tileCoords.x < 0 || tileCoords.x >= m_config.dimentions.x || tileCoords.y < 0 || tileCoords.y >= m_config.dimentions.y) ||
		(tileCoords.y * m_config.dimentions.x + tileCoords.x + 1) > m_tiles.size())
		return;

	m_tiles[tileCoords.y * m_config.dimentions.x + tileCoords.x].m_type = newType;
}

//-----------------------------------------------------------------------------------------------
Tile* Map::GetTileAt(IntVec2 tileCoords) {
	if ((tileCoords.x < 0 || tileCoords.x >= m_config.dimentions.x || tileCoords.y < 0 || tileCoords.y >= m_config.dimentions.y) ||
		(tileCoords.y * m_config.dimentions.x + tileCoords.x + 1) > m_tiles.size())
		return nullptr;

	return &m_tiles[tileCoords.y * m_config.dimentions.x + tileCoords.x];
}

//-----------------------------------------------------------------------------------------------
Tile* Map::GetTileAtWorldPos(Vec2 worldPos) {
	IntVec2 tileCoords = IntVec2(static_cast<int>(worldPos.x / TILE_SIZE), static_cast<int>(worldPos.y / TILE_SIZE));
	return GetTileAt(tileCoords);
}

//-----------------------------------------------------------------------------------------------
Entity* Map::SpawnNewEntity(EntityType type, Vec2 const& position, float orientation) {
	Entity* newEntity = nullptr;
	switch (type)
	{
	case ENTITY_TYPE_GOOD_PLAYER:
		newEntity = new Player(position, orientation);
		break;
	case ENTITY_TYPE_EVIL_SCORPIO:
		newEntity = new Scorpio(position, orientation);
		break;
	case ENTITY_TYPE_EVIL_LEO:
		newEntity = new Leo(position, orientation);
		break;
	case ENTITY_TYPE_EVIL_ARIES:
		newEntity = new Aries(position, orientation);
		break;
	case ENTITY_TYPE_GOOD_BULLET:
		newEntity = new Bullet(position, orientation, ENTITY_TYPE_GOOD_BULLET);
		break;
	case ENTITY_TYPE_EVIL_BULLET:
		newEntity = new Bullet(position, orientation, ENTITY_TYPE_EVIL_BULLET);
		break;
	case ENTITY_TYPE_GOOD_BOLT:
		newEntity = new Bullet(position, orientation, ENTITY_TYPE_GOOD_BOLT);
		break;
	case ENTITY_TYPE_EVIL_BOLT:
		newEntity = new Bullet(position, orientation, ENTITY_TYPE_EVIL_BOLT);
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
}

//-----------------------------------------------------------------------------------------------
void Map::RemoveEntityFromMap(Entity& entity) {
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
}

//-----------------------------------------------------------------------------------------------
void Map::SetMap() {
	for (int column = 0; column < m_config.dimentions.y; column++) {
		for (int row = 0; row < m_config.dimentions.x; row++) {
			if (column == 0 || row == 0 || column == m_config.dimentions.y - 1 || row == m_config.dimentions.x - 1) {
				m_tiles.push_back(
					Tile(
						IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
						m_config.boundaryTile
					)
				);
			}
			else {
				if (m_randomNumberGenerator->RollRandomFloatZeroToOne() < m_config.wallRate) {
					m_tiles.push_back(
						Tile(
							IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
							m_config.wallTile
						)
					);
				}
				else {
					if (m_config.groundSecondTile != TILE_TYPE_UNDEFINED && m_randomNumberGenerator->RollRandomFloatZeroToOne() < m_config.groundSecondTileRate) {
						m_tiles.push_back(
							Tile(
								IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
								m_config.groundSecondTile
							)
						);
					}
					else {
						m_tiles.push_back(
							Tile(
								IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
								m_config.groundTile
							)
						);
					}
				}
			}
		}
	}

	//Safe birth region
	ResetTileAt(IntVec2(1, 1), TileType::TILE_TYPE_BIRTH_POINT);
	ResetTileAt(IntVec2(2, 1), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(3, 1), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(4, 1), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(5, 1), TileType::TILE_TYPE_CERAMIC_GROUND);

	ResetTileAt(IntVec2(1, 2), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(2, 2), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(3, 2), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(4, 2), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(IntVec2(5, 2), TileType::TILE_TYPE_CERAMIC_GROUND);

	ResetTileAt(IntVec2(1, 3), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(2, 3), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(3, 3), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(4, 3), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(IntVec2(5, 3), TileType::TILE_TYPE_CERAMIC_GROUND);

	ResetTileAt(IntVec2(1, 4), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(2, 4), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(IntVec2(3, 4), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(IntVec2(4, 4), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(IntVec2(5, 4), TileType::TILE_TYPE_CERAMIC_GROUND);

	ResetTileAt(IntVec2(1, 5), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(2, 5), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(3, 5), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(4, 5), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(IntVec2(5, 5), TileType::TILE_TYPE_CERAMIC_GROUND);

	//Safe end region
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(1, 1), TileType::TILE_TYPE_END_POINT);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(2, 1), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(3, 1), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(4, 1), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(5, 1), TileType::TILE_TYPE_CERAMIC_GROUND);

	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(1, 2), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(2, 2), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(3, 2), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(4, 2), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(5, 2), TileType::TILE_TYPE_CERAMIC_GROUND);

	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(1, 3), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(2, 3), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(3, 3), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(4, 3), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(5, 3), TileType::TILE_TYPE_CERAMIC_GROUND);

	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(1, 4), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(2, 4), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(3, 4), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(4, 4), TileType::TILE_TYPE_METAL_WALL);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(5, 4), TileType::TILE_TYPE_CERAMIC_GROUND);

	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(1, 5), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(2, 5), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(3, 5), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(4, 5), TileType::TILE_TYPE_CERAMIC_GROUND);
	ResetTileAt(m_config.dimentions - IntVec2(1, 1) - IntVec2(5, 5), TileType::TILE_TYPE_CERAMIC_GROUND);

	for(int i = 0; i < m_config.ariesNum; i++) {
		while(true) {
			IntVec2 randomTileCoords = IntVec2(
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config.dimentions.x - 1),
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config.dimentions.y - 1)
			);
			Tile* tile = GetTileAt(randomTileCoords);
			if (tile != nullptr && !IsTileSolid(randomTileCoords) && !IsPointInBirthOrEndRegion(tile->GetCenterWorldPosition())) {
				SpawnNewEntity(ENTITY_TYPE_EVIL_ARIES, tile->GetCenterWorldPosition(), m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f));
				break;
			}
		}
	}

	for (int i = 0; i < m_config.leoNum; i++) {
		while (true) {
			IntVec2 randomTileCoords = IntVec2(
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config.dimentions.x - 1),
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config.dimentions.y - 1)
			);
			Tile* tile = GetTileAt(randomTileCoords);
			if (tile != nullptr && !IsTileSolid(randomTileCoords) && !IsPointInBirthOrEndRegion(tile->GetCenterWorldPosition())) {
				SpawnNewEntity(ENTITY_TYPE_EVIL_LEO, tile->GetCenterWorldPosition(), m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f));
				break;
			}
		}
	}

	for (int i = 0; i < m_config.scorpioNum; i++) {
		while (true) {
			IntVec2 randomTileCoords = IntVec2(
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config.dimentions.x - 1),
				m_randomNumberGenerator->RollRandomIntInRange(1, m_config.dimentions.y - 1)
			);
			Tile* tile = GetTileAt(randomTileCoords);
			if (tile != nullptr && !IsTileSolid(randomTileCoords) && !IsPointInBirthOrEndRegion(tile->GetCenterWorldPosition())) {
				SpawnNewEntity(ENTITY_TYPE_EVIL_SCORPIO, tile->GetCenterWorldPosition(), m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f));
				break;
			}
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
			IntVec2 entityTileCoords = IntVec2(RoundDownToInt(m_allEntities[i]->m_position.x / TILE_SIZE), RoundDownToInt(m_allEntities[i]->m_position.y / TILE_SIZE));
			Tile* nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, 0));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(0, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, 0));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(0, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}

			nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->GetWorldMesh());
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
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

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_physicsRadius
				)) {
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_isGarbage = true;
				break;
			}
		}
		if(m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_isGarbage) continue;
		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_EVIL_LEO].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_isGarbage = true;
				break;
			}
		}
		if (m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_isGarbage) continue;
		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_EVIL_ARIES].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_GOOD_BOLT].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i] == nullptr) continue;
		if (IsPointInReflectShield(m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_position) ||
			m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage) continue;

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage = true;
				break;
			}
		}
		if (m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage) continue;
		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_EVIL_LEO].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage = true;
				break;
			}
		}
		if (m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage) continue;
		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_EVIL_ARIES].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j]->GetDamage(1);
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage = true;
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
bool Map::IsPointInSolidTile(Vec2 point) {
	IntVec2 tileCoords = IntVec2(RoundDownToInt(point.x / TILE_SIZE), RoundDownToInt(point.y / TILE_SIZE));
	Tile* tile = GetTileAt(tileCoords);
	if (tile == nullptr)
		return false;
	return TileDefinition::s_definitions[tile->m_type].m_isSolid;
}

//-----------------------------------------------------------------------------------------------
bool Map::IsPointInReflectShield(Vec2 point, Vec2& out_hitNoraml) {
	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_ARIES].size(); i++) {
		if(m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]==nullptr)	continue;

		if (IsPointInsideOrientedSector2D(
			point,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_orientationDegrees,
			ARIES_SHIELD_RANGE,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius + ARIES_SHIELD_OFFSET
			)){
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
			ARIES_SHIELD_RANGE,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius + ARIES_SHIELD_OFFSET
		)) {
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
			ARIES_SHIELD_RANGE,
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius + ARIES_SHIELD_OFFSET
		)) {
			Vec2 pushDirection = (point - m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position).GetNormalized();
			point = m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position +
				pushDirection * (m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius + ARIES_SHIELD_OFFSET);
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------------------------
bool Map::IsPointInBirthOrEndRegion(Vec2 point) {
	IntVec2 tileCoords = IntVec2(RoundDownToInt(point.x / TILE_SIZE), RoundDownToInt(point.y / TILE_SIZE));
	if ((tileCoords.x >= 1 && tileCoords.x <= 5 && tileCoords.y >= 1 && tileCoords.y <= 5) ||
		(tileCoords.x >= m_config.dimentions.x - 6 && tileCoords.x <= m_config.dimentions.x - 2 &&
			tileCoords.y >= m_config.dimentions.y - 6 && tileCoords.y <= m_config.dimentions.y - 2)) {
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------------------------
bool Map::IsTileSolid(IntVec2 tileCoords) {
	Tile* tile = GetTileAt(tileCoords);
	if (tile == nullptr)
		return false;
	return TileDefinition::s_definitions[tile->m_type].m_isSolid;
}

//-----------------------------------------------------------------------------------------------
RaycastResult2D Map::RaycastVsTiles(Vec2 startPos, Vec2 forwardNormal, float maxDist) {
	RaycastResult2D result;
	result.m_rayStartPos = startPos;
	result.m_rayFwdNormal = forwardNormal;
	result.m_rayMaxLength = maxDist;

	Vec2 currentPos = startPos;
	IntVec2 lastIntPos = IntVec2(RoundDownToInt(currentPos.x / TILE_SIZE), RoundDownToInt(currentPos.y / TILE_SIZE));
	float travelDist = 0.f;
	while (travelDist < maxDist) {
		if (IsPointInSolidTile(currentPos)) {
			result.m_didImpact = true;
			result.m_impactPos = currentPos;
			result.m_impactIntPos = IntVec2(RoundDownToInt(currentPos.x / TILE_SIZE), RoundDownToInt(currentPos.y / TILE_SIZE));
			result.m_impactDist = travelDist;
			result.m_impactNormal = (lastIntPos - result.m_impactIntPos).GetVec2().GetNormalized();
			return result;
		}
		lastIntPos = IntVec2(RoundDownToInt(currentPos.x / TILE_SIZE), RoundDownToInt(currentPos.y / TILE_SIZE));
		currentPos += forwardNormal * TILE_RAYCAST_STEP;
		travelDist += TILE_RAYCAST_STEP;
	}

	result.m_impactPos = startPos + forwardNormal*maxDist;
	result.m_didImpact = false;
	return result;
}