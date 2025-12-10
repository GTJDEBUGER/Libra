#pragma once
#include "Game/Tile.hpp"
#include "Entity.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/TileHeatMap.hpp"
#include <string>
#include <map>

//-----------------------------------------------------------------------------------------------
class RandomNumberGenerator;
class Player;
class Texture;
class SpriteSheet;

//-----------------------------------------------------------------------------------------------
struct MapConfig
{
	std::string name = "undefineMap";
	std::string mapImageName = "";
	IntVec2     mapImageOffset = IntVec2(0,0);
	bool        initialPlayer = true;
	Vec2        birthPos = Vec2(15.f, 15.f);
	Vec2        endPos = Vec2(495.f, 495.f);
	IntVec2     dimentions = IntVec2(50, 50);
	float       mapTileSize = 10.f;
	std::string boundaryTile = "forestWall";
	std::string groundTile = "grassGround";
	std::string groundSecondTile = "undefineTile";
	float       groundSecondTileRate = 0.f;
	std::string wormTile1 = "stoneWall";
	int         wormTile1Num = 10;
	int         wormTile1Length = 10;
	std::string wormTile2 = "undefineTile";
	int         wormTile2Num = 0;
	int         wormTile2Length = 0;
	int         ariesNum = 10;
	int         leoNum = 10;
	int         scorpioNum = 10;
	int         capricornNum = 10;
	static std::map<std::string, MapConfig> s_configs;
	
	MapConfig() = default;
	MapConfig(
		std::string namse,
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
	);
	static void InitializeMapConfigs();
};

//-----------------------------------------------------------------------------------------------
class Map {
public:
	Map(Game* game, MapConfig* config);
	~Map();

	void						Update(float deltaSeconds);
	void						Render() const;
	void						RenderDebugInfo() const;
	void                        RenderHealthBar() const;
	void						ResetTileAt(IntVec2 tileCoords, TileDefinition* newDef);
	Tile*						GetTileAt(IntVec2 tileCoords);
	Tile*						GetTileAtWorldPos(Vec2 worldPos);
	IntVec2                     GetRandomNoneSolidPos(bool treatWaterAsSolid=true);
	void                        SetMap();
	Entity*						SpawnNewEntity(EntityType type, Vec2 const& position, float orientation, Entity* trackTarget=nullptr, float duration=0.f, float scale=1.f);
	void						AddEntityToMap(Entity& entity);
	void						RemoveEntityFromMap(Entity& entity);
	bool						IsPointInSolidTile(Vec2 point);
	bool						IsPointInReflectShield(Vec2 point, Vec2& out_hitNoraml);
	bool						IsPointInReflectShield(Vec2 point);
	bool                        IsPointInScorpio(Vec2 point);
	bool						PushPointOutOfReflectShield(Vec2& point);
	bool						IsPointInBirthOrEndRegion(Vec2 point);
	bool						IsTileSolid(IntVec2 tileCoords, bool isWaterSolid = true);
	RaycastResult2D				RaycastVsTiles(Vec2 startPos, Vec2 forwardNormal, float maxDist, bool treatWaterAsSolid=false, bool treatScorpioAsSolid = false);
	void                        PopulateDijkstraMap(TileHeatMap& out_dijkstraMap, IntVec2 startCoords, float maxCost, bool treatWaterAsSolid = true, bool treatScorpioAsSolid=false);
	
public:
	MapConfig*                  m_config;
	std::vector<Tile>           m_tiles;
	EntityList                  m_allEntities;
	EntityList                  m_entityListsByType[ENTITY_TYPE_NUM];
	EntityList                  m_entityListsByFaction[ENTITY_FACTION_NUM];
	RandomNumberGenerator*      m_randomNumberGenerator;
	Player*                     m_player                 = nullptr;
	Game*                       m_game                   = nullptr;
	TileHeatMap*                m_toEndDistance          = nullptr;
	float                       m_tileSize               = 1.f;
	Vec2                        m_entityHealthBarDimensions = Vec2(8.0f, 1.f);
	Vec2                        m_entityHealthBarOffset = Vec2(0.f, 5.f);
	Rgba8                       m_entityHealthBarBackColor = Rgba8(50, 50, 50, 255);
	Rgba8                       m_entityHealthBarFrontColor = Rgba8(255, 0, 0, 255);

private:
	void						CollideEntitiesVsEntities();
	void						CollideEntitiesVsWalls();
	void						CollideBulletsVsOthers();
	void						CollectGarbageEntities();
	void						CollectDeadEntities();
	void                        RenderHeatmap(TileHeatMap* heatMap) const;
};