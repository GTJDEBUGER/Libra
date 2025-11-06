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
Map::Map(Game* game, IntVec2 dimentions) : m_game(game), m_dimentions(dimentions) {
	m_randomNumberGenerator = new RandomNumberGenerator();

	m_player = dynamic_cast<Player*>(SpawnNewEntity(ENTITY_TYPE_GOOD_PLAYER, Vec2(25.f, 25.f), 0.f));
	SpawnNewEntity(ENTITY_TYPE_EVIL_SCORPIO, Vec2(55.f, 55.f), 0.f);
	SpawnNewEntity(ENTITY_TYPE_EVIL_LEO, Vec2(55.f, 45.f), 0.f);
	SpawnNewEntity(ENTITY_TYPE_EVIL_ARIES, Vec2(45.f, 55.f), 0.f);
	SetDefaultMap();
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

	CollideEntitiesVsEntities();
	CollideEntitiesVsWalls();
	CollideBulletsVsOthers();
	CollectGarbage();
}

//-----------------------------------------------------------------------------------------------
void Map::Render() const {
	//-------------------------------------------------------------------------------------------
	std::vector<Vertex> vertsForRender;
	for (int i = 0; i < m_tiles.size(); i++) {
		AddVertexsForAABB2D(vertsForRender, m_tiles[i].GetWorldMesh(), TileDefinition::s_definitions[m_tiles[i].m_type].m_tintColor, TileDefinition::s_definitions[m_tiles[i].m_type].m_spriteUV);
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
}

//-----------------------------------------------------------------------------------------------
void Map::ResetTileAt(IntVec2 tileCoords, TileType newType) {
	if ((tileCoords.x < 0 || tileCoords.x >= m_dimentions.x || tileCoords.y < 0 || tileCoords.y >= m_dimentions.y) ||
		(tileCoords.y * m_dimentions.x + tileCoords.x + 1) > m_tiles.size())
		return;

	m_tiles[tileCoords.y * m_dimentions.x + tileCoords.x].m_type = newType;
}

//-----------------------------------------------------------------------------------------------
Tile* Map::GetTileAt(IntVec2 tileCoords) {
	if ((tileCoords.x < 0 || tileCoords.x >= m_dimentions.x || tileCoords.y < 0 || tileCoords.y >= m_dimentions.y) ||
		(tileCoords.y * m_dimentions.x + tileCoords.x + 1) > m_tiles.size())
		return nullptr;

	return &m_tiles[tileCoords.y * m_dimentions.x + tileCoords.x];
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
void Map::SetDefaultMap() {
	//Random generate and fixed boundary
	for (int column = 0; column < m_dimentions.y; column++) {
		for (int row = 0; row < m_dimentions.x; row++) {
			if (column == 0 || row == 0 || column == m_dimentions.y - 1 || row == m_dimentions.x - 1) {
				m_tiles.push_back(
					Tile(
						IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
						TileType::TILE_TYPE_STONE
					)
				);
			}
			else {
				if (m_randomNumberGenerator->RollRandomFloatZeroToOne() > 0.80f) {
					m_tiles.push_back(
						Tile(
							IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
							TileType::TILE_TYPE_STONE
						)
					);
				}
				else {
					m_tiles.push_back(
						Tile(
							IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
							TileType::TILE_TYPE_GRASS
						)
					);
				}
			}
		}
	}

	//Safe birth region
	ResetTileAt(IntVec2(1, 1), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(2, 1), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(3, 1), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(4, 1), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(5, 1), TileType::TILE_TYPE_GRASS);

	ResetTileAt(IntVec2(1, 2), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(2, 2), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(3, 2), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(4, 2), TileType::TILE_TYPE_STONE);
	ResetTileAt(IntVec2(5, 2), TileType::TILE_TYPE_GRASS);

	ResetTileAt(IntVec2(1, 3), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(2, 3), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(3, 3), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(4, 3), TileType::TILE_TYPE_STONE);
	ResetTileAt(IntVec2(5, 3), TileType::TILE_TYPE_GRASS);

	ResetTileAt(IntVec2(1, 4), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(2, 4), TileType::TILE_TYPE_STONE);
	ResetTileAt(IntVec2(3, 4), TileType::TILE_TYPE_STONE);
	ResetTileAt(IntVec2(4, 4), TileType::TILE_TYPE_STONE);
	ResetTileAt(IntVec2(5, 4), TileType::TILE_TYPE_GRASS);

	ResetTileAt(IntVec2(1, 5), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(2, 5), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(3, 5), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(4, 5), TileType::TILE_TYPE_GRASS);
	ResetTileAt(IntVec2(5, 5), TileType::TILE_TYPE_GRASS);

	//Safe end region
	ResetTileAt(m_dimentions - IntVec2(1, 1) - IntVec2(1, 1), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) - IntVec2(2, 1), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) - IntVec2(3, 1), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) - IntVec2(4, 1), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) - IntVec2(5, 1), TileType::TILE_TYPE_GRASS);

	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(1, 2), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(2, 2), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(3, 2), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(4, 2), TileType::TILE_TYPE_STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(5, 2), TileType::TILE_TYPE_GRASS);

	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(1, 3), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(2, 3), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(3, 3), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(4, 3), TileType::TILE_TYPE_STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(5, 3), TileType::TILE_TYPE_GRASS);

	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(1, 4), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(2, 4), TileType::TILE_TYPE_STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(3, 4), TileType::TILE_TYPE_STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(4, 4), TileType::TILE_TYPE_STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(5, 4), TileType::TILE_TYPE_GRASS);

	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(1, 5), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(2, 5), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(3, 5), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(4, 5), TileType::TILE_TYPE_GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(5, 5), TileType::TILE_TYPE_GRASS);
}

//-----------------------------------------------------------------------------------------------
void Map::CollideEntitiesVsEntities() {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] == nullptr) continue;
		if (m_allEntities[i]->m_isGarbage) continue;

		for (int j = i + 1; j < m_allEntities.size(); j++) {
			if (m_allEntities[j] == nullptr) continue;
			if (m_allEntities[j]->m_isGarbage) continue;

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
		if(m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]==nullptr) break;

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_physicsRadius
				)) {
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_health--;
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
				m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j]->m_health--;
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
				m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j]->m_health--;
				m_entityListsByType[ENTITY_TYPE_GOOD_BULLET][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_GOOD_BOLT].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i] == nullptr) break;

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_EVIL_SCORPIO][j]->m_health--;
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
				m_entityListsByType[ENTITY_TYPE_EVIL_LEO][j]->m_health--;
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
				m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][j]->m_health--;
				m_entityListsByType[ENTITY_TYPE_GOOD_BOLT][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_BULLET].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i] == nullptr) break;

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_health--;
				m_entityListsByType[ENTITY_TYPE_EVIL_BULLET][i]->m_isGarbage = true;
				break;
			}
		}
	}

	for (int i = 0; i < m_entityListsByType[ENTITY_TYPE_EVIL_BOLT].size(); i++) {
		if (m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i] == nullptr) break;

		for (int j = 0; j < m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER].size(); j++) {
			if (m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j] == nullptr) continue;

			if (DoDiscsOverlap(
				m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i]->m_position,
				m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i]->m_physicsRadius,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_position,
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_physicsRadius
			)) {
				m_entityListsByType[ENTITY_TYPE_GOOD_PLAYER][j]->m_health--;
				m_entityListsByType[ENTITY_TYPE_EVIL_BOLT][i]->m_isGarbage = true;
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Map::CollectGarbage() {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i] != nullptr && m_allEntities[i]->m_isGarbage) {
			Entity* entityToRemove = m_allEntities[i];
			RemoveEntityFromMap(*m_allEntities[i]);
			entityToRemove->Die();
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
			m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_physicsRadius + 1.f
			)){
			out_hitNoraml = (point - m_entityListsByType[ENTITY_TYPE_EVIL_ARIES][i]->m_position).GetNormalized();
			return true;
		}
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
bool Map::RaycastVsTiles(Vec2 startPos, Vec2 forwardNormal, float maxDist, Vec2& out_hitPos, IntVec2& out_hitTileCoords) {
	Vec2 currentPos = startPos;
	float travelDist = 0.f;
	while (travelDist < maxDist) {
		if (IsPointInSolidTile(currentPos)) {
			out_hitPos = currentPos;
			out_hitTileCoords = IntVec2(RoundDownToInt(currentPos.x / TILE_SIZE), RoundDownToInt(currentPos.y / TILE_SIZE));
			return true;
		}
		currentPos += forwardNormal * TILE_RAYCAST_OFFSET;
		travelDist += TILE_RAYCAST_OFFSET;
	}
	out_hitPos = startPos + forwardNormal * maxDist;
	return false;
}