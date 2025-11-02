#pragma once
#include "Game/Tile.hpp"
#include "Entity.hpp"

//-----------------------------------------------------------------------------------------------
class RandomNumberGenerator;
class Player;
class Texture;
class SpriteSheet;

//-----------------------------------------------------------------------------------------------
class Map {
public:
	Map(Game* game, IntVec2 dimentions);
	~Map();

	void     Update(float deltaSeconds);
	void     Render() const;
	void     RenderDebugInfo() const;
	void     ResetTileAt(IntVec2 tileCoords, TileType newType);
	Tile*    GetTileAt(IntVec2 tileCoords);
	void     SetDefaultMap();
	Entity*  SpawnNewEntity(EntityType type, Vec2 const& position, float orientation);
	void     AddEntityToMap(Entity& entity);
	void     RemoveEntityFromMap(Entity& entity);

public:
	std::vector<Tile>           m_tiles;
	EntityList                  m_allEntities;
	EntityList                  m_entityListsByType[ENTITY_TYPE_NUM];
	IntVec2                     m_dimentions;
	RandomNumberGenerator*      m_randomNumberGenerator;
	Player*                     m_player                 = nullptr;
	Game*                       m_game                   = nullptr;
	Texture*                    m_tileTexture            = nullptr;
	SpriteSheet*                m_tileSpriteSheet        = nullptr;

private:
	void SetTileResources();
	void CollideEntitiesVsEntities();
	void CollideEntitiesVsWalls();
	void CollideBulletsVsOthers();
	bool IsPointInSolidTile(Vec2 point);
	bool IsTileSolid(IntVec2 tileCoords);
	bool RaycastVsTiles(Vec2 startPos, Vec2 forwardNormal, float maxDist, Vec2& out_hitPos, IntVec2& out_hitTileCoords);
};