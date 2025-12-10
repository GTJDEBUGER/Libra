#pragma once
#include "Game/Entity.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
class Aries : public Entity {
public:
	Aries(Vec2 startPos, float startOrientation, Map* map);
	~Aries() override = default;

	void             Update(float deltaSeconds) override;
	void             Render() const override;
	void             Die() override;

	void             RenderDebugInfo() const override;
	void             GetDamage(int damage) override;
	Vec2             GetNextTilePos();

public:
	static const int m_vertexNum = 6;

	float            m_targetAngle = 0.f;

	bool             m_canSeePlayer = false;
	bool             m_isMove = false;

	RaycastResult2D  m_raycastResult;
	float            m_shieldOffset;
	float            m_shieldRange; 
	IntVec2          m_targetCoords;
	Vec2             m_nextPos;
	std::vector<IntVec2> m_targetToMePath;

private:
	Vec2             m_toPlayer;
	float            m_distanceToPlayer = 0.f;
	float            m_turnViewRange;
	float            m_maxTurnSpeed;
	float            m_maxMoveSpeed;
};