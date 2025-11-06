#include "Game/Game.hpp"
#include "Game/GameCommon.hpp"
#include "Game/App.hpp"
#include "Game/Entity.hpp"
#include "Game/Player.hpp"
#include "Game/Map.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SimpleTriangleFont.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Core/Vertex.hpp"

//---------------------------------------------------------------------------------------------------
Game::Game()
{
	m_worldCamera = new Camera(Vec2(-m_numTilesInViewVertically * TILE_SIZE * 0.5f * VIEW_RATIO, - m_numTilesInViewVertically * TILE_SIZE * 0.5f),
							   Vec2(m_numTilesInViewVertically * TILE_SIZE * 0.5f * VIEW_RATIO, m_numTilesInViewVertically * TILE_SIZE * 0.5f));
	m_screenCamera = new Camera(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y));
	m_randomGenerator = new RandomNumberGenerator();

	for(int i = 0; i < GAME_MAX_MAPS; i++) {
		m_maps[i] = new Map(this, IntVec2(50, 50));
	}
	m_curMap = m_maps[0];
}

//---------------------------------------------------------------------------------------------------
Game::~Game()
{
	for (int i = 0; i < GAME_MAX_MAPS; i++) {
		delete m_maps[i];
		m_maps[i] = nullptr;
	}

	delete m_randomGenerator;
	m_randomGenerator = nullptr;

	delete m_worldCamera;
	m_worldCamera = nullptr;

	delete m_screenCamera;
	m_screenCamera = nullptr;
}

//---------------------------------------------------------------------------------------------------
void Game::Update(float deltaSeconds)
{
	//-----------------------------------------------------------------------------------------------
	//Update local variables
	m_deltaSeconds = deltaSeconds;
	m_gameRunTime += deltaSeconds;

	//-----------------------------------------------------------------------------------------------
	//Swap game state
	if (m_nextGameState != m_curGameState) {
		m_curGameState = m_nextGameState;

		//Invoke BGM
		switch (m_curGameState)
		{
		case GAME_ATTRACT_MODE:
			g_engine->m_audio->SetSoundPlaybackSpeed(g_app->m_playBGMPlaybackID, 0.f);
			g_engine->m_audio->SetSoundPlaybackRestart(g_app->m_attractBGMPlaybackID);
			break;
		case GAME_PLAYING_MODE:
			g_engine->m_audio->SetSoundPlaybackSpeed(g_app->m_attractBGMPlaybackID, 0.f);
			g_engine->m_audio->SetSoundPlaybackRestart(g_app->m_playBGMPlaybackID);
			break;
		default:
			break;
		}
	}

	//-----------------------------------------------------------------------------------------------
	//Update game mode
	if (m_curGameState == GAME_PLAYING_MODE) {
		g_engine->m_audio->SetSoundPlaybackSpeed(g_app->m_playBGMPlaybackID, g_app->m_timeScale);
		m_curMap->Update(deltaSeconds);
		UpdateCameras(deltaSeconds);
	}
	
	//-----------------------------------------------------------------------------------------------
	//Update attract mode
	if(m_curGameState == GAME_ATTRACT_MODE) {
		g_engine->m_audio->SetSoundPlaybackSpeed(g_app->m_attractBGMPlaybackID, g_app->m_timeScale);
	}
}

//---------------------------------------------------------------------------------------------------
void Game::Render() const
{
	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_PLAYING_MODE) {
		//-------------------------------------------------------------------------------------------
		//For GameScene
		g_engine->m_renderer->BeginCamera(*m_worldCamera);

		m_curMap->Render();

		g_engine->m_renderer->EndCamera(*m_worldCamera);

		//-------------------------------------------------------------------------------------------
		//For UI
		g_engine->m_renderer->BeginCamera(*m_screenCamera);
		
		if (g_app->m_isPause) {
			RenderPauseMask();
		}

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_ATTRACT_MODE) {
		//-------------------------------------------------------------------------------------------
		//For AttractMode
		g_engine->m_renderer->BeginCamera(*m_screenCamera);

		RenderTestAttractMode();

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (g_app->m_isDrawDebugInfo) {
		RenderDebugInfo();
	}
}


//--------------------------------------------------------------------------------------------------
void Game::SetNextGameState(GameState nextState) {
	m_nextGameState = nextState;
}

//--------------------------------------------------------------------------------------------------
GameState const Game::GetCurGameState() const {
	return m_curGameState;
}

//--------------------------------------------------------------------------------------------------
void Game::AddCameraShake(float amp) {
	m_curCameraShakeAmp = GetClamped(m_curCameraShakeAmp + amp, 0.f, CAMERA_SHAKE_MAX_AMP);
}

//---------------------------------------------------------------------------------------------------
void Game::UpdateCameras(float deltaSeconds) {
	DecayCameraShake(deltaSeconds);

	m_worldCamera->ConstrainOrthoView(Vec2(0, 0), Vec2(WORLD_SIZE_X, WORLD_SIZE_Y));
	m_worldCamera->Translate2D(Vec2(m_randomGenerator->RollRandomFloatZeroToOne() * m_curCameraShakeAmp,
		                            m_randomGenerator->RollRandomFloatZeroToOne() * m_curCameraShakeAmp));
}

//---------------------------------------------------------------------------------------------------
void Game::RenderDebugInfo() const {
	std::vector<Vertex> textVertex;
	AddVertsForTextTriangles2D(textVertex, "DRAW DEBUG INFO ON",
		Vec2(5.f, 0),
		15.f,
		Rgba8(255, 255, 255, 255));
	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_PLAYING_MODE) {
		//-------------------------------------------------------------------------------------------
		//For GameScene
		g_engine->m_renderer->BeginCamera(*m_worldCamera);

		m_curMap->RenderDebugInfo();

		g_engine->m_renderer->EndCamera(*m_worldCamera);

		//-------------------------------------------------------------------------------------------
		//For UI
		g_engine->m_renderer->BeginCamera(*m_screenCamera);

		g_engine->m_renderer->BindTexture(nullptr);
		g_engine->m_renderer->DrawVertexArray(static_cast<int>(textVertex.size()), textVertex.data());

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_ATTRACT_MODE) {
		//-------------------------------------------------------------------------------------------
		//For AttractMode
		g_engine->m_renderer->BeginCamera(*m_screenCamera);

		g_engine->m_renderer->BindTexture(nullptr);
		g_engine->m_renderer->DrawVertexArray(static_cast<int>(textVertex.size()), textVertex.data());

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	} 
}

//---------------------------------------------------------------------------------------------------
void Game::RenderPauseMask() const{
	DrawAABB(Vec2(0, 0), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y), Rgba8(0, 0, 0, 40), Rgba8(0, 0, 0, 40), Rgba8(0,0,0,40));
}

//---------------------------------------------------------------------------------------------------
void Game::RenderTestAttractMode() const {
	DrawDisc(Vec2(SCREEN_CENTER_X, SCREEN_CENTER_Y), 50.f * abs(SinDegrees(180.f * m_gameRunTime)), Rgba8(0, 0, 0, 0), Rgba8(255, 255, 255, 255));
}

//---------------------------------------------------------------------------------------------------
void Game::RenderTestGamePlay() const {
	DrawDisc(Vec2(WORLD_CENTER_X, WORLD_CENTER_Y), 5.f, Rgba8(255, 255, 255, 0), Rgba8(255, 255, 255, 255));
}

//---------------------------------------------------------------------------------------------------
void Game::RenderTestGameUI() const {
	DrawAABB(Vec2(0, 0), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y), Rgba8(255, 0, 0, 255), Rgba8(0, 255, 0, 255), Rgba8(0,0,0,0));
}

//---------------------------------------------------------------------------------------------------
void Game::DecayCameraShake(float deltaSeconds) {
	m_curCameraShakeAmp = GetClamped(m_curCameraShakeAmp - deltaSeconds * CAMERA_SHAKE_DECAYSPEED, 0.f, CAMERA_SHAKE_DECAYSPEED);
}