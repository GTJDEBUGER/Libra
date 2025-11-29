#pragma once
#include "Game/Entity.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
class Scorpio : public Entity {
public:
	Scorpio(Vec2 startPos, float startOrientation, Map* map);
	~Scorpio() override = default;

	void             Update(float deltaSeconds) override;
	void             Render() const override;
	void             Die() override;

	void             RenderDebugInfo() const override;
	void 		     GetDamage(int damage) override;

public:
	static const int m_vertexNum = 12;

	float            m_turretTargetAngle = 0.f;

	bool             m_canSeePlayer = false;
	bool             m_isShooting = false;
	float            m_shootTimer = 0.f;

	RaycastResult2D  m_raycastResult;

private:
	Vec2             m_toPlayer;
	float            m_distanceToPlayer = 0.f;
	float            m_maxTurnSpeed;
	float            m_shootViewRange;
	float            m_shootInterval;
	float            m_indicateMaxDistance;
	float            m_indicateThickness;
};