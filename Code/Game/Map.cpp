#include "Game/Map.hpp"
#include "Game/GameCommon.hpp"
#include "Game/Player.hpp"
#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Game/TileDefinition.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/SpriteDefinition.hpp"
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
	SetTileResources();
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
		m_allEntities[i]->Update(deltaSeconds);
	}

	CollideEntitiesVsEntities();
	CollideEntitiesVsWalls();
}

//-----------------------------------------------------------------------------------------------
void Map::Render() const {
	//-------------------------------------------------------------------------------------------
	std::vector<Vertex> vertsForRender;
	for (int i = 0; i < m_tiles.size(); i++) {
		AddVertexsForAABB2D(vertsForRender, m_tiles[i].m_tileMesh, TileDefinition::s_definitions[m_tiles[i].m_type].m_tintColor, TileDefinition::s_definitions[m_tiles[i].m_type].m_spriteUV);
	}
	g_engine->m_renderer->BindTexture(m_tileTexture);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(vertsForRender.size()), vertsForRender.data());

	//-------------------------------------------------------------------------------------------
	for (int i = 0; i < m_allEntities.size(); i++) {
		m_allEntities[i]->Render();
	}
}

//-----------------------------------------------------------------------------------------------
void Map::RenderDebugInfo() const {
	for (int i = 0; i < m_allEntities.size(); i++) {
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
		break;
	case ENTITY_TYPE_EVIL_LEO:
		break;
	case ENTITY_TYPE_EVIL_ARIES:
		break;
	case ENTITY_TYPE_GOOD_BULLET:
		break;
	case ENTITY_TYPE_EVIL_BULLET:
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
void Map::SetTileResources() {
	m_tileTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/Terrain_8x8.png");
	m_tileSpriteSheet = new SpriteSheet(*m_tileTexture, IntVec2(8, 8));

	//TILE_TYPE_GRASS
	TileDefinition::s_definitions.push_back(
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(56),
			Rgba8(255,255,255,255),
			false
		)
	);

	//TILE_TYPE_STONE
	TileDefinition::s_definitions.push_back(
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(26),
			Rgba8(255, 255, 255, 255),
			true
		)
	);
}

//-----------------------------------------------------------------------------------------------
void Map::CollideEntitiesVsEntities() {
	for (int i = 0; i < m_allEntities.size(); i++) {
		if (m_allEntities[i]->m_type == ENTITY_TYPE_GOOD_BULLET ||
			m_allEntities[i]->m_type == ENTITY_TYPE_EVIL_BULLET)
			continue;

		for (int j = i + 1; j < m_allEntities.size(); j++) {
			if (m_allEntities[j]->m_type == ENTITY_TYPE_GOOD_BULLET ||
				m_allEntities[j]->m_type == ENTITY_TYPE_EVIL_BULLET)
				continue;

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
		if (m_allEntities[i]->m_type == ENTITY_TYPE_GOOD_BULLET ||
			m_allEntities[i]->m_type == ENTITY_TYPE_EVIL_BULLET)
			continue;

		if(m_allEntities[i]==m_player && m_player->m_isNoClip)
			continue;

		if (m_allEntities[i]->m_isPushedByWalls) {
			IntVec2 entityTileCoords = IntVec2(RoundDownToInt(m_allEntities[i]->m_position.x / TILE_SIZE), RoundDownToInt(m_allEntities[i]->m_position.y / TILE_SIZE));
			Tile* nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, 0));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->m_tileMesh);
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(0, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->m_tileMesh);
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, 0));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->m_tileMesh);
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(0, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->m_tileMesh);
				}
			}

			nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->m_tileMesh);
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, -1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->m_tileMesh);
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(-1, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->m_tileMesh);
				}
			}
			nearbyTile = GetTileAt(entityTileCoords + IntVec2(1, 1));
			if (nearbyTile != nullptr) {
				if (TileDefinition::s_definitions[nearbyTile->m_type].m_isSolid) {
					PushDiscOutOfFixedAABB2D(m_allEntities[i]->m_position, m_allEntities[i]->m_physicsRadius, nearbyTile->m_tileMesh);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------

//-----------------------------------------------------------------------------------------------
bool Map::IsPointInSolidTile(Vec2 point) {
	IntVec2 tileCoords = IntVec2(RoundDownToInt(point.x / TILE_SIZE), RoundDownToInt(point.y / TILE_SIZE));
	Tile* tile = GetTileAt(tileCoords);
	if (tile == nullptr)
		return false;
	return TileDefinition::s_definitions[tile->m_type].m_isSolid;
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
	return false;
}