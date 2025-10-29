#pragma once
#include "Game/GameCommon.hpp"

#include "Engine/Math/Vec2.hpp"
#include "Engine/Core/Vertex.hpp"

class Game;

//-----------------------------------------------------------------------------------------------
class Entity {
public:
	virtual ~Entity()=0;
	Entity(Vec2 startPos);

	virtual void          Update(float deltaSeconds)                     = 0;
	virtual void          Render() const                                 = 0;
	virtual void          Die()                                          = 0;
				          
	bool                  IsOffWorld() const;
	Vec2                  GetForwardVector() const;
	virtual void          RenderDebugInfo() const                  = 0;
				          
	bool                  TeleportFromBoundary();
				          
public:			          
	Vec2                  m_position;
	float                 m_orientationDegrees;
	Vec2                  m_velocity;
	float                 m_angularVelocity;

	float                 m_physicsRadius;
	float                 m_cosmeticRadius;

	int                   m_health;
	bool                  m_isDead;
	bool                  m_isGarbage;

	Vertex*               m_localMesh                                    = nullptr;

	float                 m_debugLineThickness = 0.4f;
	Rgba8                 m_debugCosmeticRadiusColor = Rgba8(255, 0, 255, 255);
	Rgba8                 m_debugPhysicsRadiusColor = Rgba8(0, 255, 255, 255);
	Rgba8                 m_debugForwardDirectionColor = Rgba8(255, 0, 0, 255);
	Rgba8                 m_debugRightDirectionColor = Rgba8(0, 255, 0, 255);
	Rgba8                 m_debugVelocityColor = Rgba8(255, 255, 0, 255);
};