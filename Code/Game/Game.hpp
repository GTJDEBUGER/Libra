#pragma once
#include "Game/GameCommon.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"

class Camera;
class RandomNumberGenerator;
class Entity;
class Player;
class Map;

//-----------------------------------------------------------------------------------------------
enum GameState {
	GAME_MODE_NONE = -1,
	GAME_ATTRACT_MODE,
	GAME_PLAYING_MODE
};

//-----------------------------------------------------------------------------------------------
class Game {
public:
	Game();
	~Game();
	void                    Update(float deltaSeconds);
	void	                Render() const;
	void	                SetNextGameState(GameState nextState);
	GameState const         GetCurGameState() const;
	void	                AddCameraShake(float amp);

public:
	Camera*                 m_worldCamera                = nullptr;
	Camera*                 m_screenCamera               = nullptr;
	RandomNumberGenerator*  m_randomGenerator            = nullptr;
	Map*                    m_curMap                     = nullptr;
	Map*                    m_maps[GAME_MAX_MAPS];
	int                     m_curMapIndex                = 0;
	int                     m_numTilesInViewVertically   = 10;
	int                     m_numTilesInViewVerticallyInitial = 10;

private:
	void                    UpdateCameras(float deltaSeconds);

	void                    RenderDebugInfo() const;
	void                    RenderPauseMask() const;
	void                    RenderTestAttractMode() const;
	void                    RenderTestGamePlay() const;
	void                    RenderTestGameUI() const;

	void                    DecayCameraShake(float deltaSeconds);

private:
	GameState               m_curGameState                  = GAME_ATTRACT_MODE;
	GameState               m_nextGameState                 = GAME_ATTRACT_MODE;

	float                   m_gameRunTime                   = 0.f;
	float                   m_deltaSeconds                  = 0.f;
						    
	float                   m_curCameraShakeAmp             = 0.f;
};