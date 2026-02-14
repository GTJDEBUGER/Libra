#pragma once
#include "Engine/Core/EventSystem.hpp"

class App;
class Game;
class Camera;
class Texture;
class SpriteSheet;
class BitmapFont;
class SpriteAnimDefinition;

extern App* g_app;
extern BitmapFont* g_defaultFont;

//-----------------------------------------------------------------------------------------------
class App
{
public:
	App();
	~App();
	void RunMainLoop();
	void RunFrame();
	void Update();
	void Render();
	bool IsQuitting();
	void Reboot();
	static bool QuitApp([[maybe_unused]] EventArgs& args);

public:
	Game*        m_game                          = nullptr;
	float        m_timeScale                     = 1.f;
			     		                    	 
	bool         m_isQuitting                    = false;
	bool         m_isSlowDown                    = false;
	bool         m_isPause                       = false;
	bool         m_isReboot                      = false;
	bool         m_isSpeedUp                     = false;
	bool         m_isRunSingleStep               = false;
	bool         m_isDrawDebugInfo               = false;
	bool         m_isViewEntireMap               = false;
	int          m_heatMapDrawIndex              = 0;
	float        m_discoverSoundCooldown         = 0.f;
		    
	size_t       m_attractBGMPlaybackID;
	size_t       m_playBGMPlaybackID;

	SpriteSheet*          m_explosionSpriteSheet = nullptr;
	SpriteAnimDefinition* m_explosionAnimDef     = nullptr;
	Camera*               m_screenCamera         = nullptr;
		         
private:         
	void         HandlePlayerInput();
	void         LoadAudioResources();
	void         LoadTextureResources();
	void         SetupSpriteAnimations();
		    
private:    
	float        m_lastFrameTime           = 0.f;
};