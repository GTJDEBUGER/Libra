#pragma once
#include "Game/Entity.hpp"
#include "Engine/Math/IntVec2.hpp"

//-----------------------------------------------------------------------------------------------
class Aries : public Entity {
public:
	Aries(Vec2 startPos, float startOrientation);
	~Aries() override = default;

	void             Update(float deltaSeconds) override;
	void             Render() const override;
	void             Die() override;

	void             RenderDebugInfo() const override;

public:
	static const int m_vertexNum = 6;

	float            m_targetAngle = 0.f;

	bool             m_canSeePlayer = false;
	bool             m_isMove = false;
	float            m_randomOrientationTimer = 0.f;

	Vec2             m_hitPos;
	IntVec2          m_hitTileCoords;

private:
	Vec2             m_toPlayer;
	float            m_distanceToPlayer = 0.f;
	float			 m_randomOrientationInterval = 0.f;
};