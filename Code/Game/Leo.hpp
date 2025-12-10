#pragma once
#include "Game/Entity.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
class Leo : public Entity {
public:
	Leo(Vec2 startPos, float startOrientation, Map* map);
	~Leo() override;

	void             Update(float deltaSeconds) override;
	void             Render() const override;
	void             Die() override;

	void             RenderDebugInfo() const override;
	void 		     GetDamage(int damage) override;
	Vec2             GetNextTilePos();

public:
	static const int     m_vertexNum                 = 6;
					  	  		                 
	float                m_targetAngle               = 0.f;
					     
	bool                 m_canSeePlayer              = false;
	bool                 m_isShooting                = false;
	float                m_shootTimer                = 0.f;
	bool                 m_isMove                    = false;
					     
	RaycastResult2D      m_raycastResult;
	IntVec2              m_targetCoords;
	Vec2                 m_nextPos;
	std::vector<IntVec2> m_targetToMePath;

private:
	Vec2             m_toPlayer;
	float            m_distanceToPlayer          = 0.f;
	float            m_shootInterval             = 0.f;
	float            m_shootIntervalMin          = 0.f;
	float            m_shootIntervalMax          = 0.f;
	float            m_shootViewRange;
	float            m_maxTurnSpeed;
	float            m_turnViewRange;
	float            m_maxMoveSpeed;
};