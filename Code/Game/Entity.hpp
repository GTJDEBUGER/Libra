#pragma once
#include "Game/GameCommon.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Engine/Core/Vertex.hpp"
#include <vector>
//-----------------------------------------------------------------------------------------------
class Game;
class Map;
class TileHeatMap;

//-----------------------------------------------------------------------------------------------
enum EntityType {
	ENTITY_TYPE_UNDEFINED = -1,
	ENTITY_TYPE_GOOD_PLAYER,
	ENTITY_TYPE_EVIL_SCORPIO,
	ENTITY_TYPE_EVIL_LEO,
	ENTITY_TYPE_EVIL_ARIES,
	ENTITY_TYPE_EVIL_CAPRICORN,
	ENTITY_TYPE_GOOD_BULLET,
	ENTITY_TYPE_EVIL_BULLET,
	ENTITY_TYPE_GOOD_BOLT,
	ENTITY_TYPE_EVIL_BOLT,
	ENTITY_TYPE_EVIL_MISSILE,
	ENTITY_TYPE_GOOD_FIRE,
	ENTITY_TYPE_NEUTUAL_EXPLOSION,
	ENTITY_TYPE_NUM
};

enum EntityFaction {
	ENTITY_FACTION_UNDEFINED = -1,
	ENTITY_FACTION_GOOD,
	ENTITY_FACTION_NEUTRAL,
	ENTITY_FACTION_EVIL,
	ENTITY_FACTION_NUM
};

//-----------------------------------------------------------------------------------------------
class Entity {
public:
	virtual ~Entity()=0;
	Entity(Vec2 startPos, float startOrientation, Map* m_map);

	virtual void          Update(float deltaSeconds)                     = 0;
	virtual void          Render() const                                 = 0;
	virtual void          Die()                                          = 0;
				          
	bool                  IsOffWorld() const;
	Vec2                  GetForwardVector() const;
	virtual void          RenderDebugInfo() const                        = 0;
	virtual void          GetDamage(int damage)                          = 0;
				          
	bool                  TeleportFromBoundary();
				          
public:		
	EntityType            m_type                                         = ENTITY_TYPE_UNDEFINED;
	EntityFaction         m_faction                                      = ENTITY_FACTION_UNDEFINED;

	Vec2                  m_position;
	float                 m_orientationDegrees;
	Vec2                  m_velocity                                     = Vec2(0.f, 0.f);
	float                 m_angularVelocity                              = 0.f;

	float                 m_physicsRadius                                = 1.f;
	float                 m_cosmeticRadius                               = 1.f;
	bool                  m_isPushedByEntities                           = false;
	bool                  m_doesPushEntities                             = false;
	bool                  m_isPushedByWalls                              = false;
	bool                  m_isHitByBullets                               = false;

	int                   m_health                                       = 1;
	int                   m_maxHealth                                    = 1;
	bool                  m_isDead                                       = false;
	bool                  m_isGarbage                                    = false;
	bool                  m_isDisable                                    = false;
	bool                  m_canSwim                                      = false;

	Vertex*               m_localMesh                                    = nullptr;

	float                 m_debugLineThickness                           = 0.3f;
	Rgba8                 m_debugCosmeticCircleColor                     = Rgba8(255, 0, 255, 255);
	Rgba8                 m_debugPhysicsCircleColor                      = Rgba8(0, 255, 255, 255);
	Rgba8                 m_debugForwardDirectionColor                   = Rgba8(255, 0, 0, 255);
	Rgba8                 m_debugRightDirectionColor                     = Rgba8(0, 255, 0, 255);
	Rgba8                 m_debugVelocityColor                           = Rgba8(255, 255, 0, 255);

	Map*                  m_map;
	TileHeatMap*          m_toTargetDistance                             = nullptr;
};

//-----------------------------------------------------------------------------------------------
typedef std::vector<Entity*> EntityList;