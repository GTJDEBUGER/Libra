#include "Game/Game.hpp"
#include "Game/GameCommon.hpp"
#include "Game/App.hpp"
#include "Game/Entity.hpp"
#include "Game/Player.hpp"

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
#include "Engine/Core/VertexUtils.hpp"

#include <vector>

//---------------------------------------------------------------------------------------------------
Game::Game()
{
	m_worldCamera = new Camera(Vec2(-m_numTilesInViewVertically * TILE_SIZE * 0.5f * VIEW_RATIO, - m_numTilesInViewVertically * TILE_SIZE * 0.5f),
							   Vec2(m_numTilesInViewVertically * TILE_SIZE * 0.5f * VIEW_RATIO, m_numTilesInViewVertically * TILE_SIZE * 0.5f));
	m_screenCamera = new Camera(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y));
	m_randomGenerator = new RandomNumberGenerator();

	m_mapConfigs[0] = MapConfig(
		true,
		Vec2(15.f, 15.f),
		Vec2(285.f, 285.f),
		IntVec2(30, 30),
		TILE_TYPE_FORREST_BOUNDARY,
		TILE_TYPE_GRASS_GROUND,
		TILE_TYPE_UNDEFINED,
		0.f,
		TILE_TYPE_STONE_WALL,
		0.2f,
		5,
		10,
		5
	);

	m_mapConfigs[1] = MapConfig(
		false,
		Vec2(15.f, 15.f),
		Vec2(285.f, 585.f),
		IntVec2(30, 60),
		TILE_TYPE_STONE_BOUNDARY,
		TILE_TYPE_GRASS_GROUND,
		TILE_TYPE_DIRT_GROUND,
		0.3f,
		TILE_TYPE_BRICK_WALL,
		0.2f,
		10,
		15,
		10
	);

	m_mapConfigs[2] = MapConfig(
		false,
		Vec2(15.f, 15.f),
		Vec2(585.f, 285.f),
		IntVec2(60, 30),
		TILE_TYPE_BASE_BOUNDARY,
		TILE_TYPE_DIRT_GROUND,
		TILE_TYPE_UNDEFINED,
		0.f,
		TILE_TYPE_BRICK_WALL,
		0.2f,
		20,
		20,
		20
	);

	for(int i = 0; i < GAME_MAX_MAPS; i++) {
		m_maps[i] = new Map(this, m_mapConfigs[i]);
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
		m_lastGameState = m_curGameState;
		m_curGameState = m_nextGameState;

		//Invoke BGM
		switch (m_curGameState)
		{
		case GAME_ATTRACT_MODE:
			g_engine->m_audio->SetSoundPlaybackSpeed(g_app->m_playBGMPlaybackID, 0.f);
			g_engine->m_audio->SetSoundPlaybackRestart(g_app->m_attractBGMPlaybackID);
			break;
		case GAME_PLAYING_MODE:
			if (m_lastGameState == GAME_ATTRACT_MODE) {
				g_engine->m_audio->SetSoundPlaybackSpeed(g_app->m_attractBGMPlaybackID, 0.f);
				g_engine->m_audio->SetSoundPlaybackRestart(g_app->m_playBGMPlaybackID);
			}
			break;
		case GAME_VICTORY_MODE:
			g_engine->m_audio->SetSoundPlaybackSpeed(g_app->m_playBGMPlaybackID, 0.f);
			g_engine->m_audio->SetSoundPlaybackSpeed(g_app->m_attractBGMPlaybackID, 0.f);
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
	if (m_curGameState == GAME_GAMEOVER_MODE) {
		//-------------------------------------------------------------------------------------------
		//For GameScene
		g_engine->m_renderer->BeginCamera(*m_worldCamera);

		m_curMap->Render();

		g_engine->m_renderer->EndCamera(*m_worldCamera);

		//-------------------------------------------------------------------------------------------
		//For UI
		g_engine->m_renderer->BeginCamera(*m_screenCamera);

		RenderGameOverMask();

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_VICTORY_MODE) {
		//-------------------------------------------------------------------------------------------
		//For Victory Mode
		g_engine->m_renderer->BeginCamera(*m_screenCamera);

		RenderVictoryMask();

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_ATTRACT_MODE) {
		//-------------------------------------------------------------------------------------------
		//For AttractMode
		g_engine->m_renderer->BeginCamera(*m_screenCamera);

		RenderAttractMode();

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

//--------------------------------------------------------------------------------------------------
void Game::LoadNextMap() {
	m_curMapIndex = m_curMapIndex + 1;
	if (m_curMapIndex == GAME_MAX_MAPS) {
		m_curMapIndex = 0;
		SetNextGameState(GAME_VICTORY_MODE);
		SoundID victoryAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Victory.mp3");
		g_engine->m_audio->StartSound(victoryAudio, false, 1.0f, 0.0f, 1.0f);
	}
	Entity* player = m_curMap->m_player;
	m_curMap->RemoveEntityFromMap(*player);
	m_curMap = m_maps[m_curMapIndex];
	m_curMap->AddEntityToMap(*player);
	m_curMap->m_player = dynamic_cast<Player*>(player);
	player->m_position = m_curMap->m_config.birthPos;
}

//---------------------------------------------------------------------------------------------------
void Game::UpdateCameras(float deltaSeconds) {
	DecayCameraShake(deltaSeconds);

	m_worldCamera->ConstrainOrthoView(Vec2(0, 0), Vec2(m_curMap->m_config.dimentions.x * TILE_SIZE, m_curMap->m_config.dimentions.y * TILE_SIZE));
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
	const char* curGameState = "NONE";
	switch (m_curGameState)
	{
	case GAME_ATTRACT_MODE:
		curGameState = "ATTRACT MODE";
		break;
	case GAME_PLAYING_MODE:
		curGameState = "PLAYING MODE";
		break;
	case GAME_GAMEOVER_MODE:
		curGameState = "GAMEOVER MODE";
		break;
	default:
		break;
	}
	AddVertsForTextTriangles2D(textVertex, curGameState,
		Vec2(5.f, 15.f),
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

	//---------------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_GAMEOVER_MODE) {
		//-------------------------------------------------------------------------------------------
		//For Game Over Scene
		g_engine->m_renderer->BeginCamera(*m_screenCamera);

		g_engine->m_renderer->BindTexture(nullptr);
		g_engine->m_renderer->DrawVertexArray(static_cast<int>(textVertex.size()), textVertex.data());

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//---------------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_VICTORY_MODE) {
		//-------------------------------------------------------------------------------------------
		//For Game Over Scene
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
void Game::RenderGameOverMask() const {
	std::vector<Vertex> gameOverScreenVerts;
	AddVertexsForAABB2D(gameOverScreenVerts, AABB2(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y)), Rgba8(255, 255, 255, 200));
	Texture* gameOverScreen = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/YouDiedScreen.png");
	g_engine->m_renderer->BindTexture(gameOverScreen);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(gameOverScreenVerts.size()), gameOverScreenVerts.data());
}

//---------------------------------------------------------------------------------------------------
void Game::RenderVictoryMask() const {

	std::vector<Vertex> gameVictoryScreenVerts;
	AddVertexsForAABB2D(gameVictoryScreenVerts, AABB2(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y)), Rgba8(255, 255, 255, 200));
	Texture* gameVictoryScreen = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/VictoryScreen.jpg");
	g_engine->m_renderer->BindTexture(gameVictoryScreen);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(gameVictoryScreenVerts.size()), gameVictoryScreenVerts.data());
}

//---------------------------------------------------------------------------------------------------
void Game::RenderAttractMode() const {
	std::vector<Vertex> attractScreenVerts;
	AddVertexsForAABB2D(attractScreenVerts, AABB2(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y)), Rgba8(255, 255, 255, 200));
	Texture* playerBodyTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/AttractScreen.png");
	g_engine->m_renderer->BindTexture(playerBodyTex);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(attractScreenVerts.size()), attractScreenVerts.data());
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