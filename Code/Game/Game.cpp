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
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/SpriteAnimDefinition.hpp"

#include <vector>

//---------------------------------------------------------------------------------------------------
Game::Game()
{
	m_tileSize = g_gameConfigBlackboard.GetValue("tileSize", 0.f);
	m_tileRayCastStep = g_gameConfigBlackboard.GetValue("tileRaycastStep", 1.f);
	m_viewRatio = g_gameConfigBlackboard.GetValue("viewRatio", 0.f);
	m_cameraShakeMaxAmplitude = g_gameConfigBlackboard.GetValue("cameraShakeMaxAmplitude", 0.f);
	m_cameraShakeDecay = g_gameConfigBlackboard.GetValue("cameraShakeDecaySpeed", 0.f);
	m_screenSizeX = g_gameConfigBlackboard.GetValue("screenSizeX", 0.f);
	m_screenSizeY = g_gameConfigBlackboard.GetValue("screenSizeY", 0.f);
	m_screenCenterX = m_screenSizeX * 0.5f;
	m_screenCenterY = m_screenSizeY * 0.5f;
	m_worldSizeX = g_gameConfigBlackboard.GetValue("worldSizeX", 0.f);
	m_worldSizeY = g_gameConfigBlackboard.GetValue("worldSizeY", 0.f);
	m_worldCenterX = m_worldSizeX * 0.5f;
	m_worldCenterY = m_worldSizeY * 0.5f;
	m_cloaseDelay = g_gameConfigBlackboard.GetValue("gameOverDelay", 0.f);
	m_randomGenerator = new RandomNumberGenerator();

	for(int i = 1; i <= GAME_MAX_MAPS; i++) {
		std::string levelName = Stringf("level%d", i);
		m_maps[i - 1] = new Map(this, &MapConfig::s_configs[levelName]);
	}
	m_curMap = m_maps[0];

	if (g_app!=nullptr && g_app->m_isViewEntireMap) {
		m_numTilesInViewVertically = m_curMap->m_config->dimentions.y;
	}

	m_worldCamera = new Camera(Vec2(-m_numTilesInViewVertically * m_tileSize * 0.5f * m_viewRatio, -m_numTilesInViewVertically * m_tileSize * 0.5f),
		Vec2(m_numTilesInViewVertically * m_tileSize * 0.5f * m_viewRatio, m_numTilesInViewVertically * m_tileSize * 0.5f));
	m_screenCamera = new Camera(Vec2(0.f, 0.f), Vec2(m_screenSizeX, m_screenSizeY));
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

		CheckMapTransition(deltaSeconds);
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
	g_engine->m_renderer->ClearScreen(Rgba8(0, 0, 0, 255));
	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_PLAYING_MODE) {
		//-------------------------------------------------------------------------------------------
		//For GameScene
		g_engine->m_renderer->BeginCamera(*m_worldCamera, true);

		m_curMap->Render();

		g_engine->m_renderer->EndCamera(*m_worldCamera);

		//-------------------------------------------------------------------------------------------
		//For UI
		g_engine->m_renderer->BeginCamera(*m_screenCamera, true);
		
		if (g_app->m_isPause) {
			RenderPauseMask();
		}
		RenderMapTransitionMask();

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_GAMEOVER_MODE) {
		//-------------------------------------------------------------------------------------------
		//For GameScene
		g_engine->m_renderer->BeginCamera(*m_worldCamera, true);

		m_curMap->Render();

		g_engine->m_renderer->EndCamera(*m_worldCamera);

		//-------------------------------------------------------------------------------------------
		//For UI
		g_engine->m_renderer->BeginCamera(*m_screenCamera, true);

		RenderGameOverMask();

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_VICTORY_MODE) {
		//-------------------------------------------------------------------------------------------
		//For Victory Mode
		g_engine->m_renderer->BeginCamera(*m_screenCamera, true);

		RenderVictoryMask();

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_ATTRACT_MODE) {
		//-------------------------------------------------------------------------------------------
		//For AttractMode
		g_engine->m_renderer->BeginCamera(*m_screenCamera, true);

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
	m_curCameraShakeAmp = GetClamped(m_curCameraShakeAmp + amp, 0.f, m_cameraShakeMaxAmplitude);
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
	if (g_app->m_isViewEntireMap) {
		m_numTilesInViewVertically = m_curMap->m_config->dimentions.y;
	}
	m_curMap->AddEntityToMap(*player);
	m_curMap->m_player = dynamic_cast<Player*>(player);
	player->m_position = m_curMap->m_config->birthPos;
}

//---------------------------------------------------------------------------------------------------
void Game::UpdateCameras(float deltaSeconds) {
	DecayCameraShake(deltaSeconds);
	m_worldCamera->ConstrainOrthoView(Vec2(0, 0), Vec2(m_curMap->m_config->dimentions.x * m_tileSize, m_curMap->m_config->dimentions.y * m_tileSize));
	m_worldCamera->Translate2D(Vec2(m_randomGenerator->RollRandomFloatZeroToOne() * m_curCameraShakeAmp,
		                            m_randomGenerator->RollRandomFloatZeroToOne() * m_curCameraShakeAmp));
}

//---------------------------------------------------------------------------------------------------
void Game::RenderDebugInfo() const {
	std::vector<Vertex> textVertex;
	g_defaultFont->AddVertsForText2D(
		textVertex,
		Vec2(5.f, 0),
		15.f,
		"DRAW DEBUG INFO ON",
		Rgba8(255, 255, 255, 255));
	const char* curGameState = "CURRENT GAME MODE: NONE";
	switch (m_curGameState)
	{
	case GAME_ATTRACT_MODE:
		curGameState = "CURRENT GAME MODE: ATTRACT MODE";
		break;
	case GAME_PLAYING_MODE:
		curGameState = "CURRENT GAME MODE: PLAYING MODE";
		break;
	case GAME_GAMEOVER_MODE:
		curGameState = "CURRENT GAME MODE: GAMEOVER MODE";
		break;
	case GAME_VICTORY_MODE:
		curGameState = "CURRENT GAME MODE: VICTORY MODE";
		break;
	default:
		break;
	}
	g_defaultFont->AddVertsForText2D(
		textVertex,
		Vec2(5.f, 15.f),
		15.f,
		curGameState,
		Rgba8(255, 255, 255, 255));

	if (g_app->m_heatMapDrawIndex > 0) {
		g_defaultFont->AddVertsForText2D(
			textVertex,
			Vec2(5.f, 30.f),
			15.f,
			Stringf("CURRENT DRAW HEAT MAP OF EVIL ENTITY (%d)", g_app->m_heatMapDrawIndex - 1),
			Rgba8(255, 255, 255, 255));
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_PLAYING_MODE) {
		//-------------------------------------------------------------------------------------------
		//For GameScene
		g_engine->m_renderer->BeginCamera(*m_worldCamera, true);

		m_curMap->RenderDebugInfo();

		g_engine->m_renderer->EndCamera(*m_worldCamera);

		//-------------------------------------------------------------------------------------------
		//For UI
		g_engine->m_renderer->BeginCamera(*m_screenCamera, true);

		g_engine->m_renderer->BindTexture(&g_defaultFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray(static_cast<int>(textVertex.size()), textVertex.data());

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//---------------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_GAMEOVER_MODE) {
		//-------------------------------------------------------------------------------------------
		//For Game Over Scene
		g_engine->m_renderer->BeginCamera(*m_screenCamera, true);

		g_engine->m_renderer->BindTexture(&g_defaultFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray(static_cast<int>(textVertex.size()), textVertex.data());

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//---------------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_VICTORY_MODE) {
		//-------------------------------------------------------------------------------------------
		//For Game Over Scene
		g_engine->m_renderer->BeginCamera(*m_screenCamera, true);

		g_engine->m_renderer->BindTexture(&g_defaultFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray(static_cast<int>(textVertex.size()), textVertex.data());

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	//-----------------------------------------------------------------------------------------------
	if (m_curGameState == GAME_ATTRACT_MODE) {
		//-------------------------------------------------------------------------------------------
		//For AttractMode
		g_engine->m_renderer->BeginCamera(*m_screenCamera, true);

		g_engine->m_renderer->BindTexture(&g_defaultFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray(static_cast<int>(textVertex.size()), textVertex.data());

		g_engine->m_renderer->EndCamera(*m_screenCamera);
	} 
}

//---------------------------------------------------------------------------------------------------
void Game::RenderPauseMask() const{
	DrawAABB(Vec2(0, 0), 
			Vec2(m_screenSizeX, m_screenSizeY), 
			Rgba8(0, 0, 0, 40), 
			Rgba8(0, 0, 0, 40), 
			Rgba8(0,0,0,40));
}

//---------------------------------------------------------------------------------------------------
void Game::RenderGameOverMask() const {
	std::vector<Vertex> gameOverScreenVerts;
	AddVertexsForAABB2D(gameOverScreenVerts, 
		AABB2(Vec2(0.f, 0.f), Vec2(m_screenSizeX, m_screenSizeY)), Rgba8(255, 255, 255, 200));
	Texture* gameOverScreen = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/YouDiedScreen.png");
	g_engine->m_renderer->BindTexture(gameOverScreen);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(gameOverScreenVerts.size()), gameOverScreenVerts.data());
}

//---------------------------------------------------------------------------------------------------
void Game::RenderVictoryMask() const {

	std::vector<Vertex> gameVictoryScreenVerts;
	AddVertexsForAABB2D(gameVictoryScreenVerts, AABB2(Vec2(0.f, 0.f), Vec2(m_screenSizeX, m_screenSizeY)), Rgba8(255, 255, 255, 200));
	Texture* gameVictoryScreen = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/VictoryScreen.jpg");
	g_engine->m_renderer->BindTexture(gameVictoryScreen);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(gameVictoryScreenVerts.size()), gameVictoryScreenVerts.data());
}

//---------------------------------------------------------------------------------------------------
void Game::RenderAttractMode() const {
	std::vector<Vertex> attractScreenVerts;
	AddVertexsForAABB2D(attractScreenVerts, AABB2(Vec2(0.f, 0.f), Vec2(m_screenSizeX, m_screenSizeY)), Rgba8(255, 255, 255, 200));
	Texture* playerBodyTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/AttractScreen.png");
	g_engine->m_renderer->BindTexture(playerBodyTex);
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(attractScreenVerts.size()), attractScreenVerts.data());
}

//---------------------------------------------------------------------------------------------------
void Game::RenderTestAttractMode() const {
	DrawDisc(Vec2(m_screenCenterX, m_screenCenterY), 50.f * abs(SinDegrees(180.f * m_gameRunTime)), Rgba8(0, 0, 0, 0), Rgba8(255, 255, 255, 255));
}

//---------------------------------------------------------------------------------------------------
void Game::RenderTestGamePlay() const {
	DrawDisc(Vec2(m_worldCenterX,m_worldCenterY), 5.f, Rgba8(255, 255, 255, 0), Rgba8(255, 255, 255, 255));
}

//---------------------------------------------------------------------------------------------------
void Game::RenderTestGameUI() const {
	DrawAABB(Vec2(0, 0), Vec2(m_screenSizeX, m_screenSizeY), Rgba8(255, 0, 0, 255), Rgba8(0, 255, 0, 255), Rgba8(0,0,0,0));
}

//---------------------------------------------------------------------------------------------------
void Game::DecayCameraShake(float deltaSeconds) {
	m_curCameraShakeAmp = GetClamped(m_curCameraShakeAmp - deltaSeconds * m_cameraShakeDecay, 0.f, m_cameraShakeMaxAmplitude);
}

//---------------------------------------------------------------------------------------------------
void Game::RenderMapTransitionMask() const {
	float curAlpha = Interpolate(0.f, 255.f, m_fadeInOutTimer / m_fadeInOutDuration);
	DrawAABB(Vec2(0, 0),
		Vec2(m_screenSizeX, m_screenSizeY),
		Rgba8(0, 0, 0, static_cast<unsigned char>(curAlpha)),
		Rgba8(0, 0, 0, static_cast<unsigned char>(curAlpha)),
		Rgba8(0, 0, 0, static_cast<unsigned char>(curAlpha)));
}

//---------------------------------------------------------------------------------------------------
void Game::CheckMapTransition(float deltaSeconds) {
	if (m_isFadeOutMap) {
		m_curMap->m_player->m_canOperate = false;
		m_fadeInOutTimer += deltaSeconds;
		FadeOutMap();
		if (m_fadeInOutTimer > m_fadeInOutDuration) {
			m_fadeInOutTimer = m_fadeInOutDuration;
			LoadNextMap();
			m_isFadeOutMap = false;
			m_isFadeInMap = true;
		}
	}
	else if (m_isFadeInMap) {
		m_fadeInOutTimer -= deltaSeconds;
		FadeInMap();
		if (m_fadeInOutTimer < 0.f) {
			m_fadeInOutTimer = 0.f;
			m_curMap->m_player->m_canOperate = true;
			m_isFadeInMap = false;
		}
	}
}

//---------------------------------------------------------------------------------------------------
void Game::FadeOutMap() {
	float targetAngularSpeed = g_gameConfigBlackboard.GetValue("playerMaxTurnSpeed", 0.f) * 10.f;
	m_curMap->m_player->m_curBodyAngularSpeed = Interpolate(0.f, targetAngularSpeed, m_fadeInOutTimer / m_fadeInOutDuration);
	m_curMap->m_player->m_bodyTargetAngle = m_curMap->m_player->m_orientationDegrees + 90.f;
	m_curMap->m_player->m_curBodySpeed = 0.f;
	m_curMap->m_player->m_curTurretAngularSpeed = 0.f;
	m_curMap->m_player->m_scale = Interpolate(10.f, 0.f, m_fadeInOutTimer / m_fadeInOutDuration);
}

//---------------------------------------------------------------------------------------------------
void Game::FadeInMap() {
	float maxAngularSpeed = g_gameConfigBlackboard.GetValue("playerMaxTurnSpeed", 0.f)*10.f;
	m_curMap->m_player->m_curBodyAngularSpeed = Interpolate(0.f, maxAngularSpeed, m_fadeInOutTimer / m_fadeInOutDuration);
	m_curMap->m_player->m_bodyTargetAngle = m_curMap->m_player->m_orientationDegrees + 90.f;
	m_curMap->m_player->m_curBodySpeed = 0.f;
	m_curMap->m_player->m_curTurretAngularSpeed = 0.f;
	m_curMap->m_player->m_scale = Interpolate(10.f, 0.f, m_fadeInOutTimer / m_fadeInOutDuration);
}