#include "Game/Map.hpp"
#include "Game/GameCommon.hpp"
#include "Game/Player.hpp"
#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Engine/Renderer/Camera.hpp"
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
	SetDefaultMap();
	m_player = new Player(Vec2(25.f, 25.f));
	m_allEntities.push_back(m_player);
}

Map::~Map() {
	for (int i = 0; i < m_allEntities.size(); i++) {
		delete m_allEntities[i];
		m_allEntities[i] = nullptr;
	}

	delete m_randomNumberGenerator;
	m_randomNumberGenerator = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Map::Update(float deltaSeconds) {
	g_app->m_game->m_worldCamera->SetOrthoView(
		m_allEntities[0]->m_position - Vec2(m_game->m_numTilesInViewVertically * TILE_SIZE * 0.5f * VIEW_RATIO, m_game->m_numTilesInViewVertically * TILE_SIZE * 0.5f),
		m_allEntities[0]->m_position + Vec2(m_game->m_numTilesInViewVertically * TILE_SIZE * 0.5f * VIEW_RATIO, m_game->m_numTilesInViewVertically * TILE_SIZE * 0.5f)
	);
	for (int i = 0; i < m_allEntities.size(); i++) {
		m_allEntities[i]->Update(deltaSeconds);
	}
	RunPlayerCollideTest();
}

//-----------------------------------------------------------------------------------------------
void Map::Render() const {
	//-------------------------------------------------------------------------------------------
	std::vector<Vertex> vertsForRender;
	for (int i = 0; i < m_tiles.size(); i++) {
		if (m_tiles[i].m_type == TileType::GRASS) {
			AddVertexsForAABB2D(vertsForRender, m_tiles[i].m_tileMesh, Rgba8(0, 100, 0, 255));
		}
		else {
			AddVertexsForAABB2D(vertsForRender, m_tiles[i].m_tileMesh, Rgba8(100, 100, 100, 255));
		}
	}
	g_engine->m_renderer->BindTexture(nullptr);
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
void Map::SetDefaultMap() {
	//Random generate and fixed boundary
	for (int column = 0; column < m_dimentions.y; column++) {
		for (int row = 0; row < m_dimentions.x; row++) {
			if (column == 0 || row == 0 || column == m_dimentions.y - 1 || row == m_dimentions.x - 1) {
				m_tiles.push_back(
					Tile(
						IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
						TileType::STONE
					)
				);
			}
			else {
				if (m_randomNumberGenerator->RollRandomFloatZeroToOne() > 0.80f) {
					m_tiles.push_back(
						Tile(
							IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
							TileType::STONE
						)
					);
				}
				else {
					m_tiles.push_back(
						Tile(
							IntVec2(static_cast<int>(row * TILE_SIZE), static_cast<int>(column * TILE_SIZE)),
							TileType::GRASS
						)
					);
				}
			}
		}
	}

	//Safe birth region
	ResetTileAt(IntVec2(1, 1), TileType::GRASS);
	ResetTileAt(IntVec2(2, 1), TileType::GRASS);
	ResetTileAt(IntVec2(3, 1), TileType::GRASS);
	ResetTileAt(IntVec2(4, 1), TileType::GRASS);
	ResetTileAt(IntVec2(5, 1), TileType::GRASS);

	ResetTileAt(IntVec2(1, 2), TileType::GRASS);
	ResetTileAt(IntVec2(2, 2), TileType::GRASS);
	ResetTileAt(IntVec2(3, 2), TileType::GRASS);
	ResetTileAt(IntVec2(4, 2), TileType::STONE);
	ResetTileAt(IntVec2(5, 2), TileType::GRASS);

	ResetTileAt(IntVec2(1, 3), TileType::GRASS);
	ResetTileAt(IntVec2(2, 3), TileType::GRASS);
	ResetTileAt(IntVec2(3, 3), TileType::GRASS);
	ResetTileAt(IntVec2(4, 3), TileType::STONE);
	ResetTileAt(IntVec2(5, 3), TileType::GRASS);

	ResetTileAt(IntVec2(1, 4), TileType::GRASS);
	ResetTileAt(IntVec2(2, 4), TileType::STONE);
	ResetTileAt(IntVec2(3, 4), TileType::STONE);
	ResetTileAt(IntVec2(4, 4), TileType::STONE);
	ResetTileAt(IntVec2(5, 4), TileType::GRASS);

	ResetTileAt(IntVec2(1, 5), TileType::GRASS);
	ResetTileAt(IntVec2(2, 5), TileType::GRASS);
	ResetTileAt(IntVec2(3, 5), TileType::GRASS);
	ResetTileAt(IntVec2(4, 5), TileType::GRASS);
	ResetTileAt(IntVec2(5, 5), TileType::GRASS);

	//Safe end region
	ResetTileAt(m_dimentions - IntVec2(1, 1) - IntVec2(1, 1), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) - IntVec2(2, 1), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) - IntVec2(3, 1), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) - IntVec2(4, 1), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) - IntVec2(5, 1), TileType::GRASS);

	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(1, 2), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(2, 2), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(3, 2), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(4, 2), TileType::STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(5, 2), TileType::GRASS);

	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(1, 3), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(2, 3), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(3, 3), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(4, 3), TileType::STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(5, 3), TileType::GRASS);

	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(1, 4), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(2, 4), TileType::STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(3, 4), TileType::STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(4, 4), TileType::STONE);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(5, 4), TileType::GRASS);

	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(1, 5), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(2, 5), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(3, 5), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(4, 5), TileType::GRASS);
	ResetTileAt(m_dimentions- IntVec2(1, 1) -IntVec2(5, 5), TileType::GRASS);
}

//-----------------------------------------------------------------------------------------------
void Map::RunPlayerCollideTest() {
	if (m_player->m_isNoClip)
		return;

	IntVec2 playerTileCoords = IntVec2(RoundDownToInt(m_player->m_position.x/ TILE_SIZE), RoundDownToInt(m_player->m_position.y / TILE_SIZE));
	Tile* nearbyTile = GetTileAt(playerTileCoords + IntVec2(1, 0));
	if (nearbyTile != nullptr) {
		if (nearbyTile->m_type == STONE) {
			PushDiscOutOfFixedAABB2D(m_player->m_position, m_player->m_physicsRadius, nearbyTile->m_tileMesh);
		}
	}
	nearbyTile = GetTileAt(playerTileCoords + IntVec2(0, -1));
	if (nearbyTile != nullptr) {
		if (nearbyTile->m_type == STONE) {
			PushDiscOutOfFixedAABB2D(m_player->m_position, m_player->m_physicsRadius, nearbyTile->m_tileMesh);
		}
	}
	nearbyTile = GetTileAt(playerTileCoords + IntVec2(-1, 0));
	if (nearbyTile != nullptr) {
		if (nearbyTile->m_type == STONE) {
			PushDiscOutOfFixedAABB2D(m_player->m_position, m_player->m_physicsRadius, nearbyTile->m_tileMesh);
		}
	}
	nearbyTile = GetTileAt(playerTileCoords + IntVec2(0, 1));
	if (nearbyTile != nullptr) {
		if (nearbyTile->m_type == STONE) {
			PushDiscOutOfFixedAABB2D(m_player->m_position, m_player->m_physicsRadius, nearbyTile->m_tileMesh);
		}
	}

	nearbyTile = GetTileAt(playerTileCoords + IntVec2(1, -1));
	if (nearbyTile != nullptr) {
		if (nearbyTile->m_type == STONE) {
			PushDiscOutOfFixedAABB2D(m_player->m_position, m_player->m_physicsRadius, nearbyTile->m_tileMesh);
		}
	}
	nearbyTile = GetTileAt(playerTileCoords + IntVec2(-1, -1));
	if (nearbyTile != nullptr) {
		if (nearbyTile->m_type == STONE) {
			PushDiscOutOfFixedAABB2D(m_player->m_position, m_player->m_physicsRadius, nearbyTile->m_tileMesh);
		}
	}
	nearbyTile = GetTileAt(playerTileCoords + IntVec2(-1, 1));
	if (nearbyTile != nullptr) {
		if (nearbyTile->m_type == STONE) {
			PushDiscOutOfFixedAABB2D(m_player->m_position, m_player->m_physicsRadius, nearbyTile->m_tileMesh);
		}
	}
	nearbyTile = GetTileAt(playerTileCoords + IntVec2(1, 1));
	if (nearbyTile != nullptr) {
		if (nearbyTile->m_type == STONE) {
			PushDiscOutOfFixedAABB2D(m_player->m_position, m_player->m_physicsRadius, nearbyTile->m_tileMesh);
		}
	}
}