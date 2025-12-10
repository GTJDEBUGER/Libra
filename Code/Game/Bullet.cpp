#include "Game/Bullet.hpp"
#include "Game/GameCommon.hpp"
#include "Game/App.hpp"
#include "Game/Map.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/Texture.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/SpriteAnimDefinition.hpp"
#include "Engine/Core/EngineCommon.hpp"

//-----------------------------------------------------------------------------------------------
Bullet::Bullet(Vec2 const& position, float orientation, Map* map, EntityType bulletType, Entity* trackTarget) : Entity(position, orientation, map) {
	m_type = bulletType;
	m_isPushedByEntities = false;
	m_doesPushEntities = false;
	m_isPushedByWalls = false;
	m_isHitByBullets = false;

	m_bulletSpread = g_gameConfigBlackboard.GetValue("bulletGoodRandomSpread", 0.f);
	m_fireSpread = g_gameConfigBlackboard.GetValue("fireSpread", 0.f);
	m_fireLifeTime = g_gameConfigBlackboard.GetValue("playerFireLifeTime", 0.f);
	m_fireAngularSpeedRange = g_gameConfigBlackboard.GetValue("fireRandomAngularSpeedRange", 0.f);
	switch (m_type)
	{
	case ENTITY_TYPE_GOOD_BULLET:
		m_physicsRadius = g_gameConfigBlackboard.GetValue("bulletPhysicsRadius", 0.f);
		m_cosmeticRadius = g_gameConfigBlackboard.GetValue("bulletCosmeticRadius", 0.f);
		m_faction = ENTITY_FACTION_NEUTRAL;
		m_velocity = GetForwardVector() * g_gameConfigBlackboard.GetValue("bulletGoodSpeed", 0.f);
		m_health = 3;
		break;
	case ENTITY_TYPE_EVIL_BULLET:
		m_physicsRadius = g_gameConfigBlackboard.GetValue("bulletPhysicsRadius", 0.f);
		m_cosmeticRadius = g_gameConfigBlackboard.GetValue("bulletCosmeticRadius", 0.f);
		m_faction = ENTITY_FACTION_NEUTRAL;
		m_velocity = GetForwardVector() * g_gameConfigBlackboard.GetValue("bulletEvilSpeed", 0.f);
		m_health = 1;
		break;
	case ENTITY_TYPE_GOOD_BOLT:
		m_physicsRadius = g_gameConfigBlackboard.GetValue("boltPhysicsRadius", 0.f);
		m_cosmeticRadius = g_gameConfigBlackboard.GetValue("boltCosmeticRadius", 0.f);
		m_faction = ENTITY_FACTION_NEUTRAL;
		m_velocity = GetForwardVector() * g_gameConfigBlackboard.GetValue("boltGoodSpeed", 0.f);
		m_health = 1;
		break;
	case ENTITY_TYPE_EVIL_BOLT:
		m_physicsRadius = g_gameConfigBlackboard.GetValue("boltPhysicsRadius", 0.f);
		m_cosmeticRadius = g_gameConfigBlackboard.GetValue("boltCosmeticRadius", 0.f);
		m_faction = ENTITY_FACTION_NEUTRAL;
		m_velocity = GetForwardVector() * g_gameConfigBlackboard.GetValue("boltEvilSpeed", 0.f);
		m_health = 1;
		break;
	case ENTITY_TYPE_EVIL_MISSILE:
		m_physicsRadius = g_gameConfigBlackboard.GetValue("missilePhysicsRadius", 0.f);
		m_cosmeticRadius = g_gameConfigBlackboard.GetValue("missleCosmeticRadius", 0.f);
		m_trackTarget = trackTarget;
		m_speed = g_gameConfigBlackboard.GetValue("missileEvilSpeed", 0.f);
		m_faction = ENTITY_FACTION_NEUTRAL;
		m_velocity = GetForwardVector() * m_speed;
		m_health = 1;
		break;
	case ENTITY_TYPE_GOOD_FIRE:
		m_physicsRadius = g_gameConfigBlackboard.GetValue("firePhysicsRadius", 0.f);
		m_cosmeticRadius = g_gameConfigBlackboard.GetValue("fireCosmeticRadius", 0.f);
		m_trackTarget = trackTarget;
		m_speed = g_gameConfigBlackboard.GetValue("fireGoodSpeed", 0.f);
		m_faction = ENTITY_FACTION_NEUTRAL;
		m_velocity = GetForwardVector().GetRotatedByDegrees(m_map->m_randomNumberGenerator->RollRandomFloatInRange(-m_fireSpread, m_fireSpread)) * m_speed;
		m_health = 1;
		m_angularVelocity = m_map->m_randomNumberGenerator->RollRandomFloatInRange(-m_fireAngularSpeedRange, m_fireAngularSpeedRange);
		break;
	default:
		m_faction = ENTITY_FACTION_UNDEFINED;
		break;
	}
	m_maxHealth = m_health;

	m_localMesh = new Vertex[m_vertexNum];
	m_localMesh[0] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[1] = Vertex(Vec3(0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 1));
	m_localMesh[2] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));

	m_localMesh[3] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[4] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));
	m_localMesh[5] = Vertex(Vec3(-0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 0)); 
	
	if (g_app->m_game->m_curMap->IsPointInSolidTile(m_position)) {
		PushDiscOutOfFixedAABB2D(
			m_position,
			m_physicsRadius,
			g_app->m_game->m_curMap->GetTileAtWorldPos(m_position)->GetWorldMesh()
		);
	}

	g_app->m_game->m_curMap->PushPointOutOfReflectShield(m_position);
}

//-----------------------------------------------------------------------------------------------
void Bullet::Update(float deltaSeconds) {
	if (m_isGarbage) return;

	m_runTime += deltaSeconds;
	if (m_type == ENTITY_TYPE_GOOD_FIRE && m_runTime > m_fireLifeTime) {
		m_isGarbage = true;
		return;
	}

	if (m_trackTarget != nullptr) {
		m_velocity = (m_trackTarget->m_position - m_position).GetNormalized() * m_speed;
	}

	Vec2 nextPosition = m_position + m_velocity * deltaSeconds;
	bool hasHitWall = g_app->m_game->m_curMap->IsPointInSolidTile(nextPosition);
	Vec2 reflectShieldNormal;
	bool hasHitReflectShield = g_app->m_game->m_curMap->IsPointInReflectShield(nextPosition, reflectShieldNormal);

	if (!hasHitWall && !hasHitReflectShield && (m_type == ENTITY_TYPE_GOOD_BULLET || m_type == ENTITY_TYPE_GOOD_BOLT || m_type == ENTITY_TYPE_GOOD_FIRE)) {
		if (m_type == ENTITY_TYPE_GOOD_FIRE)
			m_orientationDegrees += m_angularVelocity * deltaSeconds;
		else
			m_orientationDegrees = m_velocity.GetOrientationDegrees();

		m_position = nextPosition;
	}
	else if (!hasHitWall && (m_type == ENTITY_TYPE_EVIL_BULLET || m_type == ENTITY_TYPE_EVIL_BOLT || m_type == ENTITY_TYPE_EVIL_MISSILE)) {
		m_orientationDegrees = m_velocity.GetOrientationDegrees();
		m_position = nextPosition;
	}
	else if(hasHitWall){
		SoundID hitAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/BulletBounce.wav");
		g_engine->m_audio->StartSound(hitAudio, false, 1.0f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(1.f, 1.2f));

		IntVec2 hitTileCoords = IntVec2(static_cast<int>(nextPosition.x / g_app->m_game->m_tileSize), static_cast<int>(nextPosition.y / g_app->m_game->m_tileSize));
		IntVec2 currentTileCoords = IntVec2(static_cast<int>(m_position.x / g_app->m_game->m_tileSize), static_cast<int>(m_position.y / g_app->m_game->m_tileSize));
		IntVec2 hitNormal = currentTileCoords - hitTileCoords;

		Vec2 spreadReflectNormal = hitNormal.GetVec2().GetRotatedByDegrees(g_app->m_game->m_randomGenerator->RollRandomFloatInRange(-m_bulletSpread, m_bulletSpread)).GetNormalized();
		m_velocity.Reflect(spreadReflectNormal);
		m_orientationDegrees = m_velocity.GetOrientationDegrees();
		m_position += m_velocity * deltaSeconds;

		m_health--;
	}
	else if (hasHitReflectShield && (m_type == ENTITY_TYPE_GOOD_BULLET || m_type == ENTITY_TYPE_GOOD_BOLT)) {
		SoundID hitAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/BulletRicochet.wav");
		g_engine->m_audio->StartSound(hitAudio, false, 1.0f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(1.f, 1.2f));

		m_velocity.Reflect(reflectShieldNormal);
		m_orientationDegrees = m_velocity.GetOrientationDegrees();
		m_position += m_velocity * deltaSeconds;

		m_health--;
	}

	if (m_health <= 0) {
		m_isGarbage = true;
	}
}

//-----------------------------------------------------------------------------------------------
void Bullet::Render() const {
	if (m_isGarbage) return;

	Vertex m_worldMesh[m_vertexNum];
	for (int i = 0; i < m_vertexNum; i++)
	{
		m_worldMesh[i] = m_localMesh[i];
	}

	Texture* bulletTex = nullptr;
	SpriteDefinition curFrame = g_app->m_explosionAnimDef->GetSpriteDefAtFraction(m_runTime/m_fireLifeTime);
	AABB2 curFrameUV = curFrame.GetUvs();

	switch (m_type)
	{
	case ENTITY_TYPE_GOOD_BULLET:
		bulletTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/FriendlyBullet.png");
		TransformVertexArrayScaleNoneUniform(m_vertexNum, m_worldMesh, Vec2(2.f, 1.f), m_orientationDegrees, m_position);
		break;
	case ENTITY_TYPE_EVIL_BULLET:
		bulletTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyBullet.png");
		TransformVertexArrayScaleNoneUniform(m_vertexNum, m_worldMesh, Vec2(2.f, 1.f), m_orientationDegrees, m_position);
		break;
	case ENTITY_TYPE_GOOD_BOLT:
		bulletTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/FriendlyBolt.png");
		TransformVertexArrayScaleNoneUniform(m_vertexNum, m_worldMesh, Vec2(2.f, 1.f), m_orientationDegrees, m_position);
		break;
	case ENTITY_TYPE_EVIL_BOLT:
		bulletTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyBolt.png");
		TransformVertexArrayScaleNoneUniform(m_vertexNum, m_worldMesh, Vec2(2.f, 1.f), m_orientationDegrees, m_position);
		break;
	case ENTITY_TYPE_EVIL_MISSILE:
		bulletTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyBullet.png");
		TransformVertexArrayScaleNoneUniform(m_vertexNum, m_worldMesh, Vec2(2.f, 1.f), m_orientationDegrees, m_position);
		break;
	case ENTITY_TYPE_GOOD_FIRE:
		bulletTex = &(curFrame.GetTexture());
		m_worldMesh[0].m_uvTexCoords = Vec2(curFrameUV.m_mins.x, curFrameUV.m_maxs.y);
		m_worldMesh[1].m_uvTexCoords = Vec2(curFrameUV.m_maxs.x, curFrameUV.m_maxs.y);
		m_worldMesh[2].m_uvTexCoords = Vec2(curFrameUV.m_maxs.x, curFrameUV.m_mins.y);

		m_worldMesh[3].m_uvTexCoords = Vec2(curFrameUV.m_mins.x, curFrameUV.m_maxs.y);
		m_worldMesh[4].m_uvTexCoords = Vec2(curFrameUV.m_maxs.x, curFrameUV.m_mins.y);
		m_worldMesh[5].m_uvTexCoords = Vec2(curFrameUV.m_mins.x, curFrameUV.m_mins.y);
		TransformVertexArrayScaleNoneUniform(m_vertexNum, m_worldMesh, Vec2(7.f, 7.f), m_orientationDegrees, m_position);
		g_engine->m_renderer->SetBlendMode(BlendMode::ADDITIVE);
		break;
	default:
		break;
	}

	g_engine->m_renderer->BindTexture(bulletTex);
	g_engine->m_renderer->DrawVertexArray(m_vertexNum, m_worldMesh);
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
}

//-----------------------------------------------------------------------------------------------
void Bullet::Die() {
	if(m_type!=ENTITY_TYPE_GOOD_FIRE)
	m_map->SpawnNewEntity(
		ENTITY_TYPE_NEUTUAL_EXPLOSION,
		m_position,
		m_map->m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f),
		nullptr,
		0.25f,
		5.f
	);

	m_isDead = true;
}

//-----------------------------------------------------------------------------------------------
void Bullet::RenderDebugInfo() const {

	DrawCircle(m_position, m_cosmeticRadius, m_debugCosmeticCircleColor, m_debugLineThickness);
	DrawCircle(m_position, m_physicsRadius, m_debugPhysicsCircleColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector() * 5.f, m_debugForwardDirectionColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector().GetRotatedBy90Degrees() * 5.f, m_debugRightDirectionColor, m_debugLineThickness);

	//DrawLine(m_position, m_position + m_velocity, m_debugVelocityColor, m_debugLineThickness);
}

//-----------------------------------------------------------------------------------------------
void Bullet::GetDamage(int damage) {
	m_health -= damage;
}