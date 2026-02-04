#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Game/GameCommon.hpp"
#include "Game/Player.hpp"
#include "Game/Map.hpp"
#include "Game/TileDefinition.hpp"

#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Time.hpp"
#include "Engine//Renderer/Camera.hpp"
#include "Engine/Core/DevConsole.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Renderer/SpriteAnimDefinition.hpp"
#include "ThirdParty/TinyXML2/tinyxml2.h"

App* g_app = nullptr;
BitmapFont* g_defaultFont = nullptr;

//-----------------------------------------------------------------------------------------------
bool TestCallback([[maybe_unused]] EventArgs& args) {
	g_engine->m_devConsole->AddLine(DevConsoleLineType::INFO_DEBUG, "This is a test callback function");
	return false;
}

bool SubscribeEvent([[maybe_unused]] EventArgs& args ) {
	std::string eventName = args.GetValue("eventName", "defaultEvent");
	g_engine->m_eventSystem->SubscribeEventCallbackFunction(eventName.data(), TestCallback);

	g_engine->m_devConsole->AddLine(DevConsoleLineType::INFO_DEBUG,Stringf("Subscribe \"TestCallbak\" to %s", eventName.data()));
	return false;
}

bool UnsubscribeEvent([[maybe_unused]] EventArgs& args) {
	std::string eventName = args.GetValue("eventName", "defaultEvent");
	g_engine->m_eventSystem->UnsubscribeEventCallbackFunction(eventName.data(), TestCallback);

	g_engine->m_devConsole->AddLine(DevConsoleLineType::INFO_DEBUG, Stringf("Unsubscribe \"TestCallbak\" from %s", eventName.data()));
	return false;
}

//-----------------------------------------------------------------------------------------------
App::App()
{
	XmlDocument doc;
	doc.LoadFile("Data/GameConfig.xml");
	for (XmlElement* i = doc.FirstChildElement(); i != nullptr; i = i->NextSiblingElement()) {
		g_gameConfigBlackboard.PopulateFromXmlElementAttributes(*i);
	}

	EngineConfig config;
	config.m_windowConfig.m_clientAspect = g_gameConfigBlackboard.GetValue("windowAspect", 1.0f);
	config.m_windowConfig.m_windowTitle = g_gameConfigBlackboard.GetValue("windowName", "FAILED_PARSE_GAMECONFIG");
	new Engine(config);

	g_engine->m_devConsole->AddLine(DevConsoleLineType::INFO_DEBUG, "Engine construct successfully");

	TileDefinition::InitializeTileDefs();
	MapConfig::InitializeMapConfigs();

	g_defaultFont = g_engine->m_renderer->CreateOrGetBitmapFontFromFile("Data/Fonts/SquirrelFixedFont.png");

	m_game = new Game();

	g_engine->m_devConsole->AddLine(DevConsoleLineType::INFO_DEBUG, "Map construct successfully");

	m_lastFrameTime = static_cast<float>(GetCurrentTimeSeconds());

	LoadAudioResources();
	LoadTextureResources();
	SetupSpriteAnimations();

	g_engine->m_devConsole->AddLine(DevConsoleLineType::INFO_DEBUG, "Assets load successfully");

	g_engine->m_eventSystem->SubscribeEventCallbackFunction("subscribe", SubscribeEvent);
	g_engine->m_eventSystem->SubscribeEventCallbackFunction("unsubscribe", UnsubscribeEvent);

	g_engine->m_eventSystem->SubscribeEventCallbackFunction("quit", App::QuitApp);
}

//-----------------------------------------------------------------------------------------------
App::~App()
{
	delete m_explosionAnimDef;
	m_explosionAnimDef = nullptr;
	delete m_explosionSpriteSheet;
	m_explosionSpriteSheet = nullptr;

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
		if (m_isReboot) {
			Reboot();
			m_isReboot = false;
			return;
		}
		if (m_game != nullptr) {
			HandlePlayerInput();
			Update();
			Render();
		}
	g_engine->EndFrame();

}

//-----------------------------------------------------------------------------------------------
void App::Update() {
	//-------------------------------------------------------------------------------------------
	float currentFrameTime = static_cast<float>(GetCurrentTimeSeconds());
	float deltaSeconds = currentFrameTime - m_lastFrameTime;

	m_timeScale = 1.f;
	float debugSpeedupTimeScale = g_gameConfigBlackboard.GetValue("debugSpeedupTimescale", 1.f);
	float debugSlowdownTimeScale = g_gameConfigBlackboard.GetValue("debugSlowdownTimescale", 1.f);
	if (m_isSpeedUp) {
		m_timeScale *= debugSpeedupTimeScale;
	}
	if (m_isSlowDown) {
		m_timeScale *= debugSlowdownTimeScale;
	}
	if (m_isPause) {
		m_timeScale *= 0.f;
	}

	if (m_isRunSingleStep) {
		m_isRunSingleStep = false;
		m_isPause = true;

		m_timeScale =  (m_isSlowDown ? debugSlowdownTimeScale : 1.f) * (m_isSpeedUp ? debugSpeedupTimeScale : 1.f);
	}

	//-------------------------------------------------------------------------------------------
	m_discoverSoundCooldown -= deltaSeconds * m_timeScale;
	if (m_discoverSoundCooldown < 0) {
		m_discoverSoundCooldown = 0.f;
	}
	m_game->Update(deltaSeconds * m_timeScale);

	//-------------------------------------------------------------------------------------------
	m_lastFrameTime = currentFrameTime;
}

//-----------------------------------------------------------------------------------------------
void App::Render() {
	//-------------------------------------------------------------------------------------------
	m_game->Render();

	//-------------------------------------------------------------------------------------------
	g_engine->m_renderer->BeginCamera(*m_game->m_screenCamera);
	g_engine->m_devConsole->Render(
		AABB2(
			Vec2(0.f, 0.f),
			Vec2(m_game->m_screenSizeX, m_game->m_screenSizeY)
		),
		*g_defaultFont
	);
	g_engine->m_renderer->EndCamera(*m_game->m_screenCamera);
}

//-----------------------------------------------------------------------------------------------
bool App::IsQuitting() {
	return m_isQuitting;
}

//-----------------------------------------------------------------------------------------------
void App::Reboot()
{
	delete m_game;
	m_game = new Game();
}

//-----------------------------------------------------------------------------------------------
bool App::QuitApp([[maybe_unused]] EventArgs& args) {
	g_app->m_isQuitting = true;
	return true;
}

//-----------------------------------------------------------------------------------------------
void App::HandlePlayerInput(){

	//Keyboard input
	//-------------------------------------------------------------------------------------------
	//Debug Game

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F5)) {
		SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
		g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);
		g_engine->m_devConsole->ToggleMode(DevConsoleMode::OPEN_FULL);
	}

	if (g_engine->m_devConsole->GetMode() == DevConsoleMode::OPEN_FULL) {
		if (g_engine->m_input->WasKeyJustPressed('I')) {
			g_engine->m_devConsole->AddLine(DevConsoleLineType::INFO_DEBUG, "Start input command...");
			g_engine->m_devConsole->ResetInputBuffer();
			g_engine->m_devConsole->SetMode(DevConsoleMode::OPEN_FULL_INPUT);
		}
	}
	else if (g_engine->m_devConsole->GetMode() == DevConsoleMode::OPEN_FULL_INPUT) {
		for (int i = 'A'; i < 'Z'; i++) {
			if (g_engine->m_input->WasKeyJustPressed((unsigned char)i)) {
				if (g_engine->m_input->IsKeyDown(KEYCODE_SHIFT))
					g_engine->m_devConsole->InputToBuffer(static_cast<unsigned char>(i));
				else
					g_engine->m_devConsole->InputToBuffer(static_cast<unsigned char>(i + 32));
			}
		}
		for(int i = '0'; i <= '9'; i++) {
			if (g_engine->m_input->WasKeyJustPressed((unsigned char)i)) {
				g_engine->m_devConsole->InputToBuffer(static_cast<unsigned char>(i));
			}
		}
		if (g_engine->m_input->WasKeyJustPressed('=')) {
			g_engine->m_devConsole->InputToBuffer('=');
		}
		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_SPACE)) {
			g_engine->m_devConsole->InputToBuffer(KEYCODE_SPACE);
		}
		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_BACKSPACEE)) {
			g_engine->m_devConsole->RemoveFromInputBuffer();
		}
		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ENTER)) {
			g_engine->m_devConsole->ExcuteInputBuffer();
			g_engine->m_devConsole->SetMode(DevConsoleMode::OPEN_FULL);
		}
	}

	if (g_engine->m_devConsole->GetMode() == DevConsoleMode::OPEN_FULL_INPUT) return;

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F1)) {
		SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
		g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);
		m_isDrawDebugInfo = !m_isDrawDebugInfo;
		if (!m_isDrawDebugInfo) {
			m_heatMapDrawIndex = 0;
		}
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
				m_game->m_numTilesInViewVertically = m_game->m_curMap->m_config->dimentions.y;
			}
			else {
				m_game->m_numTilesInViewVertically = m_game->m_numTilesInViewVerticallyInitial;
			}
		}
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F6)) {
		if (m_isDrawDebugInfo) {
			bool checkFlag = true;
			SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
			g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);
			do {
				m_heatMapDrawIndex++;
				m_heatMapDrawIndex %= m_game->m_curMap->m_entityListsByFaction[ENTITY_FACTION_EVIL].size() + 1;
				if (m_heatMapDrawIndex - 1 > -1 && m_game->m_curMap->m_entityListsByFaction[ENTITY_FACTION_EVIL][m_heatMapDrawIndex - 1] != nullptr) {
					checkFlag = m_game->m_curMap->m_entityListsByFaction[ENTITY_FACTION_EVIL][m_heatMapDrawIndex - 1]->m_toTargetDistance == nullptr;
				}
				else {
					break;
				}
			} while (checkFlag);
		}
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F7)) {
		g_engine->m_eventSystem->FireEvent("Test");
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F8)) {
		m_isReboot = true;
		return;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F9)) {
		if (m_game->GetCurGameState() == GAME_PLAYING_MODE && !m_game->m_isFadeInMap && !m_game->m_isFadeOutMap) {
			SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/Click.mp3");
			g_engine->m_audio->StartSound(clickAudio, false, 1.0f, 0.0f, 1.0f);

			m_game->m_isFadeOutMap = true;
		}

		if (m_isViewEntireMap) {
			m_game->m_numTilesInViewVertically = m_game->m_curMap->m_config->dimentions.y;
		}
		else {
			m_game->m_numTilesInViewVertically = m_game->m_numTilesInViewVerticallyInitial;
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

	if (m_game!=nullptr && m_game->m_curMap != nullptr && (m_game->m_curMap->m_player->m_canOperate || m_game->GetCurGameState() != GAME_PLAYING_MODE) ) {
		//Control Game
		//-------------------------------------------------------------------------------------------
		bool isKeyboardMove = false;
		bool isKeyboardShoot = false;
		bool isKeyboardFire = false;
		bool isKeyboardAim = false;

		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC)) {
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

		if (targetDirection != Vec2(0, 0)) {
			isKeyboardMove = true;
			m_game->m_curMap->m_player->m_curBodySpeed = g_gameConfigBlackboard.GetValue("playerMaxMoveSpeed", 0.f);
			m_game->m_curMap->m_player->m_curBodyAngularSpeed = g_gameConfigBlackboard.GetValue("playerMaxTurnSpeed", 0.f);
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
			m_game->m_curMap->m_player->m_curTurretAngularSpeed = g_gameConfigBlackboard.GetValue("playerTurrentMaxTurnSpeed", 0.f);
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
					m_game->m_curMap->m_player->m_shootTimer = g_gameConfigBlackboard.GetValue("playerShootInterval", 0.f);
				}
				m_game->m_curMap->m_player->m_isShooting = true;
			}
		}
		if (g_engine->m_input->WasKeyJustReleased(KEYCODE_SPACE)) {
			if (m_game->GetCurGameState() == GAME_PLAYING_MODE || m_game->GetCurGameState() == GAME_GAMEOVER_MODE) {
				m_game->m_curMap->m_player->m_isShooting = false;
			}
		}

		if (g_engine->m_input->IsKeyDown('F')) {
			if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
				isKeyboardFire = true;
				if (!m_game->m_curMap->m_player->m_isFire) {
					m_game->m_curMap->m_player->m_fireTimer = g_gameConfigBlackboard.GetValue("playerFireInterval", 0.f);
				}
				m_game->m_curMap->m_player->m_isFire = true;
			}
		}
		if (g_engine->m_input->WasKeyJustReleased('F')) {
			if (m_game->GetCurGameState() == GAME_PLAYING_MODE || m_game->GetCurGameState() == GAME_GAMEOVER_MODE) {
				m_game->m_curMap->m_player->m_isFire = false;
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
				m_game->m_curMap->m_player->m_curBodySpeed = g_engine->m_input->GetController(0).GetLeftStick().GetMagnitude() * g_gameConfigBlackboard.GetValue("playerMaxMoveSpeed", 0.f);
				m_game->m_curMap->m_player->m_curBodyAngularSpeed = g_gameConfigBlackboard.GetValue("playerMaxTurnSpeed", 0.f);
				m_game->m_curMap->m_player->m_bodyTargetAngle = g_engine->m_input->GetController(0).GetLeftStick().GetPosition().GetOrientationDegrees();
			}
			else if (!isKeyboardMove) {
				m_game->m_curMap->m_player->m_curBodySpeed = 0;
				m_game->m_curMap->m_player->m_curBodyAngularSpeed = 0;
			}

			//-------------------------------------------------------------------------------------------
			if (g_engine->m_input->GetController(0).GetRightStick().GetMagnitude() > 0.f) {
				m_game->m_curMap->m_player->m_curTurretAngularSpeed = g_gameConfigBlackboard.GetValue("playerTurrentMaxTurnSpeed", 0.f);
				m_game->m_curMap->m_player->m_turretTargetAngle = g_engine->m_input->GetController(0).GetRightStick().GetPosition().GetOrientationDegrees();
			}
			else if (!isKeyboardAim) {
				m_game->m_curMap->m_player->m_curTurretAngularSpeed = 0;
			}

			//-------------------------------------------------------------------------------------------
			if (g_engine->m_input->GetController(0).GetRightTrigger() > 0.5f) {
				if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
					if (!m_game->m_curMap->m_player->m_isShooting) {
						m_game->m_curMap->m_player->m_shootTimer = g_gameConfigBlackboard.GetValue("playerShootInterval", 0.f);
					}
					m_game->m_curMap->m_player->m_isShooting = true;
				}
			}
			else if (g_engine->m_input->GetController(0).GetRightTrigger() < 0.5f && !isKeyboardShoot) {
				if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
					m_game->m_curMap->m_player->m_isShooting = false;
				}
			}

			if (g_engine->m_input->GetController(0).GetLeftTrigger() > 0.5f) {
				if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
					if (!m_game->m_curMap->m_player->m_isFire) {
						m_game->m_curMap->m_player->m_fireTimer = g_gameConfigBlackboard.GetValue("playerFireInterval", 0.f);
					}
					m_game->m_curMap->m_player->m_isFire = true;
				}
			}
			else if (g_engine->m_input->GetController(0).GetLeftTrigger() < 0.5f && !isKeyboardFire) {
				if (m_game->GetCurGameState() == GAME_PLAYING_MODE) {
					m_game->m_curMap->m_player->m_isFire = false;
				}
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
	g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyDiscover.mp3");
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
	g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/Explosion_5x5.png");
}

//-----------------------------------------------------------------------------------------------
void App::SetupSpriteAnimations() {
	m_explosionSpriteSheet = new SpriteSheet(*(g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/Explosion_5x5.png")), IntVec2(5,5));
	m_explosionAnimDef = new SpriteAnimDefinition(*m_explosionSpriteSheet, 0, 23, 23, SpriteAnimPlaybackType::LOOP);
}
