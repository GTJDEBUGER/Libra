#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Game/GameCommon.hpp"
#include "Game/Player.hpp"
#include "Game/Map.hpp"
#include "Game/TileDefinition.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Time.hpp"
#include "Engine//Renderer/Camera.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Audio/AudioSystem.hpp"

App* g_app = nullptr;

//-----------------------------------------------------------------------------------------------
App::App()
{
	EngineConfig config;
	config.m_windowConfig.m_clientAspect = 2.f;
	config.m_windowConfig.m_windowTitle = "SD1-A06: Libra Prototype";
	new Engine(config);

	m_game = new Game();

	m_lastFrameTime = static_cast<float>(GetCurrentTimeSeconds());

	LoadAudioResources();
	LoadTextureResources();
	InitialTileResources();
}

//-----------------------------------------------------------------------------------------------
App::~App()
{
	delete m_game;
	m_game = nullptr;
	delete g_engine;
	g_engine = nullptr;
}

//-----------------------------------------------------------------------------------------------
void App::RunMainLoop() {
	while (!IsQuitting())
	{
		RunFrame();
	}
}

//-----------------------------------------------------------------------------------------------
void App::RunFrame()
{
	//-------------------------------------------------------------------------------------------
	g_engine->BeginFrame();		
		HandlePlayerInput();

		if (m_isShutdown) {
			m_isShutdown = false;
			return;
		}

		Update();
		Render();
	g_engine->EndFrame();

}

//-----------------------------------------------------------------------------------------------
void App::Update() {
	//-------------------------------------------------------------------------------------------
	float currentFrameTime = static_cast<float>(GetCurrentTimeSeconds());
	float deltaSeconds = currentFrameTime - m_lastFrameTime;

	m_timeScale = 1.f;
	if (m_isSpeedUp) {
		m_timeScale *= DEBUG_SPEEDUP_TIMESCALE;
	}
	if (m_isSlowDown) {
		m_timeScale *= DEBUG_SLOWDOWN_TIMESCALE;
	}
	if (m_isPause) {
		m_timeScale *= 0.f;
	}

	if (m_isRunSingleStep) {
		m_isRunSingleStep = false;
		m_isPause = true;

		m_timeScale =  (m_isSlowDown ? DEBUG_SLOWDOWN_TIMESCALE : 1.f) * (m_isSpeedUp ? DEBUG_SPEEDUP_TIMESCALE : 1.f);
	}

	//-------------------------------------------------------------------------------------------
	m_game->Update(deltaSeconds * m_timeScale);

	//-------------------------------------------------------------------------------------------
	m_lastFrameTime = currentFrameTime;
}

//-----------------------------------------------------------------------------------------------
void App::Render() {
	m_game->Render();
}

//-----------------------------------------------------------------------------------------------
bool App::IsQuitting() {
	return m_isQuitting;
}

//-----------------------------------------------------------------------------------------------
void App::Shutdown()
{
	delete g_app;
	g_app = new App();
}

//-----------------------------------------------------------------------------------------------
void App::HandlePlayerInput(){

	//Keyboard input
	//-------------------------------------------------------------------------------------------
	//Debug Game
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F1)) {
		SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
		g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);
		m_isDrawDebugInfo = !m_isDrawDebugInfo;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F2)) {
		SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
		g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);
		m_game->m_curMap->m_player->m_isInvincible = !m_game->m_curMap->m_player->m_isInvincible;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F3)) {
		SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
		g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);
		m_game->m_curMap->m_player->m_isNoClip = !m_game->m_curMap->m_player->m_isNoClip;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F4)) {
		SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
		g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

		m_isViewEntireMap = !m_isViewEntireMap;

		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			if (m_isViewEntireMap) {
				m_game->m_numTilesInViewVertically = m_game->m_curMap->m_config.dimentions.y;
			}
			else {
				m_game->m_numTilesInViewVertically = m_game->m_numTilesInViewVerticallyInitial;
			}
		}
	}
	
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F8)) {
		Shutdown();
		m_isShutdown = true;
		return;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F9)) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
			g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

			m_game->LoadNextMap();
		}
	}

	if (g_engine->m_input->IsKeyDown('T') || g_engine->m_input->WasKeyJustPressed('T')) {
		if (g_engine->m_input->WasKeyJustPressed('T')) {
			SoundID cheatAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Debug_TestAudio.mp3");
			g_engine->m_audio->StartSound(cheatAudio, false, 1.0f, 0.0f, 0.5f);
		}

		m_isSlowDown = true;
	}

	if (g_engine->m_input->IsKeyDown('Y') || g_engine->m_input->WasKeyJustPressed('Y')) {
		if (g_engine->m_input->WasKeyJustPressed('Y')) {
			SoundID cheatAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Debug_TestAudio.mp3");
			g_engine->m_audio->StartSound(cheatAudio, false, 1.0f, 0.0f, 2.f);
		}

		m_isSpeedUp = true;
	}

	if (g_engine->m_input->WasKeyJustPressed('P')) {
		if (m_game->GetCurGameState() == GAME_ATTRACT_MODE) {
			SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
			g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

			delete m_game;
			m_game = new Game();
			m_game->SetNextGameState(GAME_PLAYING_MODE);
		}
		else if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			SoundID pauseAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Pause.mp3");
			g_engine->m_audio->StartSound(pauseAudio, false, 1.0f, 0.0f, 1.0f);

			m_isPause = !m_isPause;
		}
		else if (m_game->GetCurGameState() == GAME_VICTORY_MODE) {
			SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
			g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

			m_isPause = false;
			m_game->SetNextGameState(GAME_ATTRACT_MODE);
		}
	}

	if (g_engine->m_input->WasKeyJustPressed('O')) {
		m_isRunSingleStep = true;
	}

	if (g_engine->m_input->WasKeyJustReleased('T')) {
		m_isSlowDown = false;
	}

	if (g_engine->m_input->WasKeyJustReleased('Y')) {
		m_isSpeedUp = false;
	}

	//Control Game
	//-------------------------------------------------------------------------------------------
	bool isKeyboardMove = false;
	bool isKeyboardShoot = false;
	bool isKeyboardAim = false;

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC)) {
		if (m_game->GetCurGameState() == GAME_ATTRACT_MODE) {
			m_isQuitting = true;
		}
		else if(m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			if (m_isPause) {

				SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
				g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

				m_isPause = false;
				m_game->SetNextGameState(GAME_ATTRACT_MODE);
			}
			else {

				SoundID pauseAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Pause.mp3");
				g_engine->m_audio->StartSound(pauseAudio, false, 1.0f, 0.0f, 1.0f);

				m_isPause = true;
			}
		}
		else if (m_game->GetCurGameState() == GAME_GAMEOVER_MODE) {
			m_isPause = false;
			m_game->SetNextGameState(GAME_ATTRACT_MODE);
		}
	}

	//-------------------------------------------------------------------------------------------
	Vec2 targetDirection = Vec2(0, 0);
	if (g_engine->m_input->IsKeyDown('W')) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			targetDirection += Vec2(0, 1);
		}
	}

	if (g_engine->m_input->IsKeyDown('A')) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			targetDirection += Vec2(-1, 0);
		}
	}

	if (g_engine->m_input->IsKeyDown('S')) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			targetDirection += Vec2(0, -1);
		}
	}

	if (g_engine->m_input->IsKeyDown('D')) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			targetDirection += Vec2(1, 0);
		}
	}

	if (targetDirection != Vec2(0,0)) {
		isKeyboardMove = true;
		m_game->m_curMap->m_player->m_curBodySpeed = PLAYER_MAX_MOVE_SPEED;
		m_game->m_curMap->m_player->m_curBodyAngularSpeed = PLAYER_MAX_TURN_SPEED;
		m_game->m_curMap->m_player->m_bodyTargetAngle = targetDirection.GetOrientationDegrees();
	}
	else {
		m_game->m_curMap->m_player->m_curBodySpeed = 0.f;
		m_game->m_curMap->m_player->m_curBodyAngularSpeed = 0.f;
	}

	//-------------------------------------------------------------------------------------------
	targetDirection = Vec2(0, 0);
	if (g_engine->m_input->IsKeyDown('I')) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			targetDirection += Vec2(0, 1);
		}
	}

	if (g_engine->m_input->IsKeyDown('J')) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			targetDirection += Vec2(-1, 0);
		}
	}

	if (g_engine->m_input->IsKeyDown('K')) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			targetDirection += Vec2(0, -1);
		}
	}

	if (g_engine->m_input->IsKeyDown('L')) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			targetDirection += Vec2(1, 0);
		}
	}

	if (targetDirection != Vec2(0, 0)) {
		isKeyboardAim = true;
		m_game->m_curMap->m_player->m_curTurretAngularSpeed = PLAYER_TURRET_MAX_TURN_SPEED;
		m_game->m_curMap->m_player->m_turretTargetAngle = targetDirection.GetOrientationDegrees();
	}
	else {
		m_game->m_curMap->m_player->m_curTurretAngularSpeed = 0.f;
	}

	//-------------------------------------------------------------------------------------------
	if (g_engine->m_input->IsKeyDown(KEYCODE_SPACE)) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
			isKeyboardShoot = true;
			if (!m_game->m_curMap->m_player->m_isShooting) {
				m_game->m_curMap->m_player->m_shootTimer = PLAYER_SHOOT_INTERVAL;
			}
			m_game->m_curMap->m_player->m_isShooting = true;
		}
	}
	if (g_engine->m_input->WasKeyJustReleased(KEYCODE_SPACE)) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE || m_game->GetCurGameState()==GAME_GAMEOVER_MODE) {
			m_game->m_curMap->m_player->m_isShooting = false;
		}
	}

	//-------------------------------------------------------------------------------------------
	if (g_engine->m_input->WasKeyJustPressed('N')) {
		if (m_game->m_curMap->m_player->m_isDisable && (m_game->GetCurGameState() == GAME_GAMEOVER_MODE || m_game->GetCurGameState() == GAME_PLAYING_MODE)) {
			SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
			g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

			m_game->SetNextGameState(GAME_PLAYING_MODE);
			m_game->m_curMap->m_player->Respawn();
		}
	}

	//Xbox controller input
	//-------------------------------------------------------------------------------------------
	//Control Game
	//-------------------------------------------------------------------------------------------
	if (g_engine->m_input->GetController(0).IsConnected()) {
		if (g_engine->m_input->GetController(0).WasButtonJustPressed(XboxButtonID::GAMEPAD_START)) {
			if (m_game->GetCurGameState() == GAME_ATTRACT_MODE) {
				SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
				g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

				delete m_game;
				m_game = new Game();
				m_game->SetNextGameState(GAME_PLAYING_MODE);
			}
			else if (m_game->m_curMap->m_player->m_isDisable && (m_game->GetCurGameState() == GAME_GAMEOVER_MODE || m_game->GetCurGameState() == GAME_PLAYING_MODE)) {
				SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
				g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

				m_game->SetNextGameState(GAME_PLAYING_MODE);
				m_game->m_curMap->m_player->Respawn();
			}
			else if (m_game->GetCurGameState() == GAME_VICTORY_MODE) {
				SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
				g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

				m_isPause = false;
				m_game->SetNextGameState(GAME_ATTRACT_MODE);
			}

		}

		if (g_engine->m_input->GetController(0).WasButtonJustPressed(XboxButtonID::GAMEPAD_BACK)) {
			if (m_game->GetCurGameState() == GAME_ATTRACT_MODE) {
				m_isQuitting = true;
			}
			else if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {

				if (m_isPause) {
					SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
					g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

					m_isPause = false;
					m_game->SetNextGameState(GAME_ATTRACT_MODE);
				}
				else {
					SoundID pauseAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Pause.mp3");
					g_engine->m_audio->StartSound(pauseAudio, false, 1.0f, 0.0f, 1.0f);

					m_isPause = true;
				}
			}
			else if (m_game->GetCurGameState() == GAME_GAMEOVER_MODE) {

				SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
				g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

				m_isPause = false;
				m_game->SetNextGameState(GAME_ATTRACT_MODE);
			}
			else if (m_game->GetCurGameState() == GAME_VICTORY_MODE) {
				SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
				g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

				m_isPause = false;
				m_game->SetNextGameState(GAME_ATTRACT_MODE);
			}
		}

		//-------------------------------------------------------------------------------------------
		if (g_engine->m_input->GetController(0).GetLeftStick().GetMagnitude() > 0.f) {
			m_game->m_curMap->m_player->m_curBodySpeed = g_engine->m_input->GetController(0).GetLeftStick().GetMagnitude() * PLAYER_MAX_MOVE_SPEED;
			m_game->m_curMap->m_player->m_curBodyAngularSpeed = PLAYER_MAX_TURN_SPEED;
			m_game->m_curMap->m_player->m_bodyTargetAngle = g_engine->m_input->GetController(0).GetLeftStick().GetPosition().GetOrientationDegrees();
		}
		else if(!isKeyboardMove){
			m_game->m_curMap->m_player->m_curBodySpeed = 0;
			m_game->m_curMap->m_player->m_curBodyAngularSpeed = 0;
		}

		//-------------------------------------------------------------------------------------------
		if (g_engine->m_input->GetController(0).GetRightStick().GetMagnitude() > 0.f) {
			m_game->m_curMap->m_player->m_curTurretAngularSpeed = PLAYER_TURRET_MAX_TURN_SPEED;
			m_game->m_curMap->m_player->m_turretTargetAngle = g_engine->m_input->GetController(0).GetRightStick().GetPosition().GetOrientationDegrees();
		}
		else if(!isKeyboardAim){
			m_game->m_curMap->m_player->m_curTurretAngularSpeed = 0;
		}

		//-------------------------------------------------------------------------------------------
		if (g_engine->m_input->GetController(0).GetRightTrigger() > 0.5f) {
			if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
				if (!m_game->m_curMap->m_player->m_isShooting) {
					m_game->m_curMap->m_player->m_shootTimer = PLAYER_SHOOT_INTERVAL;
				}
				m_game->m_curMap->m_player->m_isShooting = true;
			}
		}
		else if (g_engine->m_input->GetController(0).GetRightTrigger() < 0.5f && !isKeyboardShoot) {
			if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
				m_game->m_curMap->m_player->m_isShooting = false;
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void App::LoadAudioResources() {
	g_engine->m_audio->CreateOrGetSound("Data/Audio/Debug_TestAudio.mp3");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/BulletBounce.wav");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/BulletRicochet.wav");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyDied.wav");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyHit.wav");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyShoot.wav");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/Pause.mp3");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/PlayerHit.wav");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/PlayerShootNormal.ogg");
	g_engine->m_audio->CreateOrGetSound("Data/Audio/Victory.mp3");
	SoundID attractBGM = g_engine->m_audio->CreateOrGetSound("Data/Audio/Attract_BGM.mp3");
	m_attractBGMPlaybackID = g_engine->m_audio->StartSound(attractBGM, true, 1.0f, 0.f, 0.f);
	SoundID playBGM = g_engine->m_audio->CreateOrGetSound("Data/Audio/Play_BGM.mp3");
	m_playBGMPlaybackID = g_engine->m_audio->StartSound(playBGM, true, 1.0f, 0.f, 0.f);
}

//-----------------------------------------------------------------------------------------------
void App::LoadTextureResources() {
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/AttractScreen.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyBolt.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyBullet.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyCannon.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyTank2.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyTank4.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyTurretBase.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/FriendlyBolt.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/FriendlyBullet.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/PlayerTankBase.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/PlayerTankTop.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/Terrain_8x8.png");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/VictoryScreen.jpg");
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/YouDiedScreen.png");
}

//-----------------------------------------------------------------------------------------------
void App::InitialTileResources() {
	m_tileTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/Terrain_8x8.png");
	m_tileSpriteSheet = new SpriteSheet(*m_tileTexture, IntVec2(8, 8));

	TileDefinition::s_definitions[TILE_TYPE_GRASS_GROUND] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(0),
			Rgba8(255, 255, 255, 255),
			false
		);

	TileDefinition::s_definitions[TILE_TYPE_STONE_WALL] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(26),
			Rgba8(255, 255, 255, 255),
			true
		);

	TileDefinition::s_definitions[TILE_TYPE_DIRT_GROUND] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(21),
			Rgba8(255, 255, 255, 255),
			false
		);

	TileDefinition::s_definitions[TILE_TYPE_BRICK_WALL] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(34),
			Rgba8(255, 255, 255, 255),
			true
		);

	TileDefinition::s_definitions[TILE_TYPE_CERAMIC_GROUND] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(51),
			Rgba8(255, 255, 255, 255),
			false
		);

	TileDefinition::s_definitions[TILE_TYPE_METAL_WALL] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(53),
			Rgba8(255, 255, 255, 255),
			true
		);

	TileDefinition::s_definitions[TILE_TYPE_BIRTH_POINT] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(56),
			Rgba8(255, 255, 255, 255),
			false
		);

	TileDefinition::s_definitions[TILE_TYPE_END_POINT] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(57),
			Rgba8(255, 255, 255, 255),
			false
		);

	TileDefinition::s_definitions[TILE_TYPE_FORREST_BOUNDARY] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(6),
			Rgba8(255, 255, 255, 255),
			true
		);

	TileDefinition::s_definitions[TILE_TYPE_STONE_BOUNDARY] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(16),
			Rgba8(255, 255, 255, 255),
			true
		);

	TileDefinition::s_definitions[TILE_TYPE_BASE_BOUNDARY] =
		TileDefinition(
			m_tileSpriteSheet->GetSpriteUVs(55),
			Rgba8(255, 255, 255, 255),
			true
		);
}