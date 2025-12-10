#pragma once
#include "Game/Entity.hpp"

//-----------------------------------------------------------------------------------------------
class Player : public Entity {
public:
	Player(Vec2 startPos, float startOrientation, Map* map);
	~Player() override = default;

	void             Update(float deltaSeconds) override;
	void             Render() const override;
	void             Die() override;

	void             RenderDebugInfo() const override;
	void 		     GetDamage(int damage) override;
	void             Respawn();

public:
	static const int m_vertexNum           = 12;
	float            m_curBodySpeed        = 0.f;
	float            m_curBodyAngularSpeed = 0.f;
	float            m_bodyTargetAngle     = 0.f;

	float            m_curTurretAngularSpeed = 0.f;
	float            m_turretOrientation   = 0.f;
	float            m_turretTargetAngle   = 0.f;

	bool             m_isShooting          = false;
	bool             m_isFire              = false;
	float            m_shootTimer          = 0.f;
	float            m_fireTimer           = 0.f;

	float            m_gameOverTimer       = 0.f;

	bool             m_isNoClip            = false;
	bool             m_isInvincible        = false;
	bool             m_canOperate          = true;

	float            m_scale               = 10.f;

private:
	float            m_shootInterval;
	float            m_fireInterval;
};