#pragma once
#include "Game/Entity.hpp"

class Player : public Entity {
public:
	Player(Game* game, Vec2 startPos);
	~Player() override = default;

	void             Update(float deltaSeconds) override;
	void             Render() const override;
	void             Die() override;

public:
	static const int m_vertexNum           = 12;
	float            m_curBodySpeed        = 0.f;
	float            m_curBodyAngularSpeed = 0.f;
	float            m_bodyTargetAngle     = 0.f;

	float            m_curTurretAngularSpeed = 0.f;
	float            m_turretOrientation   = 0.f;
	float            m_turretTargetAngle   = 0.f;
};