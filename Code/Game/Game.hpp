#pragma once
#include "Game/GameCommon.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"

class Camera;
class RandomNumberGenerator;
class Entity;
class Player;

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
	Player*                 m_player                     = nullptr;

private:
	void                    UpdateCameras(float deltaSeconds);

	void                    RenderDebugInfo() const;
	void                    RenderEntityDebugInfo(Entity* entity) const;
	void                    RenderTestAttractMode() const;
	void                    RenderTestGamePlay() const;
	void                    RenderTestGameUI() const;

	void                    DecayCameraShake(float deltaSeconds);

private:
	GameState               m_curGameState                  = GAME_ATTRACT_MODE;
	GameState               m_nextGameState                 = GAME_ATTRACT_MODE;

	float                   m_gameRunTime                   = 0.f;
	float                   m_deltaSeconds                  = 0.f;

	float                   m_debugLineThickness            = 0.2f;
	Rgba8                   m_debugCosmeticRadiusColor      = Rgba8(255, 0, 255, 255);
	Rgba8                   m_debugPhysicsRadiusColor       = Rgba8(100, 100, 255, 255);
	Rgba8                   m_debugForwardDirectionColor    = Rgba8(255, 0, 0, 255);
	Rgba8                   m_debugRightDirectionColor      = Rgba8(0, 255, 0, 255);
	Rgba8                   m_debugVelocityColor            = Rgba8(255, 255, 0, 255);
						    
	float                   m_curCameraShakeAmp             = 0.f;
};