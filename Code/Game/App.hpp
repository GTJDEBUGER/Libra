#pragma once

class App;
class Game;
class Camera;
class Texture;
class SpriteSheet;
class BitmapFont;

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
	void Shutdown();

public:
	Game*        m_game                         = nullptr;
	float        m_timeScale                    = 1.f;
			     		                    
	bool         m_isQuitting                   = false;
	bool         m_isSlowDown                   = false;
	bool         m_isPause                      = false;
	bool         m_isShutdown                   = false;
	bool         m_isSpeedUp                    = false;
	bool         m_isRunSingleStep              = false;
	bool         m_isDrawDebugInfo              = false;
	bool         m_isViewEntireMap              = false;
	int          m_heatMapDrawIndex             = 0;
		    
	size_t       m_attractBGMPlaybackID;
	size_t       m_playBGMPlaybackID;
		         
private:         
	void         HandlePlayerInput();
	void         LoadAudioResources();
	void         LoadTextureResources();
		    
private:    
	float        m_lastFrameTime           = 0.f;
};