#pragma once

class App;
class Game;
class Camera;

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
	Game* m_game                        = nullptr;
					                    
	bool m_isQuitting                   = false;
	bool m_isSlowDown                   = false;
	bool m_isPause                      = false;
	bool m_isShutdown                   = false;
	bool m_isRunSingleStep              = false;
	bool m_isDrawDebugInfo              = false;
	bool m_isViewEntireMap              = false;

private:
	void HandlePlayerInput();
	void LoadAudioResources();

private:
	float m_lastFrameTime               = 0.f;
	float m_timeScale                   = 1.f;
};