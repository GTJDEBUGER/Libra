#pragma once
#include "Game/GameCommon.hpp"
#include "Game/Map.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"

class Camera;
class RandomNumberGenerator;
class Entity;
class Player;
class Map;
struct MapConfig;

//-----------------------------------------------------------------------------------------------
enum GameState {
	GAME_MODE_NONE = -1,
	GAME_ATTRACT_MODE,
	GAME_PLAYING_MODE,
	GAME_GAMEOVER_MODE,
	GAME_VICTORY_MODE,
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
	void                    LoadNextMap();

public:
	Camera*                 m_worldCamera                = nullptr;
	Camera*                 m_screenCamera               = nullptr;
	RandomNumberGenerator*  m_randomGenerator            = nullptr;
	Map*                    m_curMap                     = nullptr;
	Map*                    m_maps[GAME_MAX_MAPS];
	int                     m_curMapIndex                = 0;
	int                     m_numTilesInViewVertically   = 10;
	int                     m_numTilesInViewVerticallyInitial = 10;
	float                   m_tileSize;
	float                   m_tileRayCastStep;
	float                   m_viewRatio;
	float                   m_cameraShakeMaxAmplitude;
	float                   m_cameraShakeDecay;
	float                   m_screenSizeX;
	float                   m_screenSizeY;
	float                   m_screenCenterX;
	float                   m_screenCenterY;
	float					m_worldSizeX;
	float                   m_worldSizeY;
	float                   m_worldCenterX;
	float                   m_worldCenterY;
	float                   m_cloaseDelay;
	
	bool                    m_isFadeOutMap               = false;
	bool                    m_isFadeInMap                = false;
	float                   m_fadeInOutDuration          = 1.f;

private:
	void                    UpdateCameras(float deltaSeconds);

	void                    RenderDebugInfo() const;
	void                    RenderPauseMask() const;
	void                    RenderGameOverMask() const;
	void                    RenderVictoryMask() const;
	void                    RenderAttractMode() const;
	void                    RenderTestAttractMode() const;
	void                    RenderTestGamePlay() const;
	void                    RenderTestGameUI() const;
	void                    RenderMapTransitionMask() const;

	void                    DecayCameraShake(float deltaSeconds);
	void                    CheckMapTransition(float deltaSeconds);
	void                    FadeOutMap();
	void                    FadeInMap();

private:
	GameState               m_lastGameState                 = GAME_ATTRACT_MODE;
	GameState               m_curGameState                  = GAME_ATTRACT_MODE;
	GameState               m_nextGameState                 = GAME_ATTRACT_MODE;

	float                   m_gameRunTime                   = 0.f;
	float                   m_deltaSeconds                  = 0.f;
						    
	float                   m_curCameraShakeAmp             = 0.f;

	float                   m_fadeInOutTimer                = 0.f;
};