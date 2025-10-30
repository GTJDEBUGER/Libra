#pragma once
#include "Game/Tile.hpp"
#include "Entity.hpp"

//-----------------------------------------------------------------------------------------------
class RandomNumberGenerator;
class Player;

//-----------------------------------------------------------------------------------------------
class Map {
public:
	Map(Game* game, IntVec2 dimentions);
	~Map();

	void  Update(float deltaSeconds);
	void  Render() const;
	void  RenderDebugInfo() const;
	void  ResetTileAt(IntVec2 tileCoords, TileType newType);
	Tile* GetTileAt(IntVec2 tileCoords);
	void  SetDefaultMap();

public:
	std::vector<Tile>           m_tiles;
	IntVec2                     m_dimentions;
	RandomNumberGenerator*      m_randomNumberGenerator;
	Player*                     m_player                 = nullptr;
	Game*                       m_game                   = nullptr;
	std::vector< Entity* >      m_allEntities;

private:
	void RunPlayerCollideTest();
};