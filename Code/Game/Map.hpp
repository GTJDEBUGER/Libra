#pragma once
#include "Game/Tile.hpp"
#include "Entity.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
class RandomNumberGenerator;
class Player;
class Texture;
class SpriteSheet;

//-----------------------------------------------------------------------------------------------
struct MapConfig
{
	bool     initialPlayer = true;
	Vec2     birthPos = Vec2(15.f, 15.f);
	Vec2     endPos = Vec2(495.f, 495.f);
	IntVec2  dimentions = IntVec2(50, 50);
	TileType boundaryTile = TILE_TYPE_FORREST_BOUNDARY;
	TileType groundTile = TILE_TYPE_GRASS_GROUND;
	TileType groundSecondTile = TILE_TYPE_UNDEFINED;
	float    groundSecondTileRate = 0.3f;
	TileType wallTile = TILE_TYPE_STONE_WALL;
	float    wallRate = 0.2f;
	int      ariesNum = 10;
	int      leoNum = 10;
	int      scorpioNum = 10;
	
	MapConfig() = default;
	MapConfig(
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
	);
};

//-----------------------------------------------------------------------------------------------
class Map {
public:
	Map(Game* game, MapConfig config);
	~Map();

	void                Update(float deltaSeconds);
	void                Render() const;
	void                RenderDebugInfo() const;
	void                ResetTileAt(IntVec2 tileCoords, TileType newType);
	Tile*               GetTileAt(IntVec2 tileCoords);
	Tile*               GetTileAtWorldPos(Vec2 worldPos);
	void                SetMap();
	Entity*             SpawnNewEntity(EntityType type, Vec2 const& position, float orientation);
	void                AddEntityToMap(Entity& entity);
	void                RemoveEntityFromMap(Entity& entity);
	bool                IsPointInSolidTile(Vec2 point);
	bool                IsPointInReflectShield(Vec2 point, Vec2& out_hitNoraml);
	bool                IsPointInReflectShield(Vec2 point);
	bool                PushPointOutOfReflectShield(Vec2& point);
	bool                IsPointInBirthOrEndRegion(Vec2 point);
	bool                IsTileSolid(IntVec2 tileCoords);
	RaycastResult2D     RaycastVsTiles(Vec2 startPos, Vec2 forwardNormal, float maxDist);

public:
	MapConfig                   m_config;
	std::vector<Tile>           m_tiles;
	EntityList                  m_allEntities;
	EntityList                  m_entityListsByType[ENTITY_TYPE_NUM];
	RandomNumberGenerator*      m_randomNumberGenerator;
	Player*                     m_player                 = nullptr;
	Game*                       m_game                   = nullptr;

private:
	void InitialTileResources();
	void CollideEntitiesVsEntities();
	void CollideEntitiesVsWalls();
	void CollideBulletsVsOthers();
	void CollectGarbageEntities();
	void CollectDeadEntities();
};