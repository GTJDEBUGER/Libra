#pragma once

class App;
class Game;
class Camera;
class Texture;
class SpriteSheet;

extern App* g_app;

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
	Texture*     m_tileTexture                  = nullptr;
	SpriteSheet* m_tileSpriteSheet              = nullptr;
		    
	size_t  m_attractBGMPlaybackID;
	size_t  m_playBGMPlaybackID;
		    
private:    
	void    HandlePlayerInput();
	void    LoadAudioResources();
	void    LoadTextureResources();
	void	InitialTileResources();
		    
private:    
	float        m_lastFrameTime           = 0.f;
};