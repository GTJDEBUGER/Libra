#include "Game/Leo.hpp"
#include "Game/Game.hpp"
#include "Game/App.hpp"
#include "Game/Map.hpp"
#include "Game/Player.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"

//-----------------------------------------------------------------------------------------------
Leo::Leo(Vec2 startPos, float startOrientation) : Entity(startPos, startOrientation) {
	m_type = ENTITY_TYPE_EVIL_LEO;
	m_faction = ENTITY_FACTION_EVIL;
	m_physicsRadius = LEO_PHYSICS_RADIUS;
	m_cosmeticRadius = LEO_COSMETIC_RADIUS;
	m_doesPushEntities = true;
	m_isPushedByEntities = true;
	m_isPushedByWalls = true;
	m_isHitByBullets = true;
	m_health = 10;
	m_shootInterval = LEO_SHOOT_INTERVAL_MIN;
	m_randomOrientationInterval = LEO_RANDOM_ORIENTATION_INTERVAL_MIN;

	//-------------------------------------------------------------------------------------------
	m_localMesh = new Vertex[m_vertexNum];
	m_localMesh[0] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[1] = Vertex(Vec3(0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 1));
	m_localMesh[2] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));

	m_localMesh[3] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[4] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));
	m_localMesh[5] = Vertex(Vec3(-0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 0));
}

//-----------------------------------------------------------------------------------------------
void Leo::Update(float deltaSeconds) {
	if (m_health <= 0) {
		m_isGarbage = true;
		return;
	}

	//-------------------------------------------------------------------------------------------
	if (!g_app->m_game->m_curMap->m_player->m_isDisable) {
		m_toPlayer = g_app->m_game->m_curMap->m_player->m_position - m_position;
		m_distanceToPlayer = m_toPlayer.GetLength();
		
		m_raycastResult = g_app->m_game->m_curMap->RaycastVsTiles(m_position, m_toPlayer / m_distanceToPlayer, m_distanceToPlayer);
		if (!m_raycastResult.m_didImpact) {
			m_canSeePlayer = true;
		}
		else {
			m_canSeePlayer = false;
		}
	}
	else {
		m_canSeePlayer = false;
	}

	//-------------------------------------------------------------------------------------------
	if (m_canSeePlayer) {
		m_targetAngle = m_toPlayer.GetOrientationDegrees();

		if (abs(m_orientationDegrees - m_toPlayer.GetOrientationDegrees()) < LEO_TURN_VIEW_RANGE) {
			m_isMove = true;
		}
		else {
			m_isMove = false;
		}

		if (abs(m_orientationDegrees - m_toPlayer.GetOrientationDegrees()) < LEO_SHOOT_VIEW_RANGE) {
			m_isShooting = true;
		}
		else {
			m_isShooting = false;
		}
	}
	else {
		m_randomOrientationTimer += deltaSeconds;
		if (m_randomOrientationTimer >= m_randomOrientationInterval) {
			m_randomOrientationTimer = 0.f;
			m_randomOrientationInterval = g_app->m_game->m_randomGenerator->RollRandomFloatInRange(LEO_RANDOM_ORIENTATION_INTERVAL_MIN, LEO_RANDOM_ORIENTATION_INTERVAL_MAX);
			m_targetAngle = g_app->m_game->m_randomGenerator->RollRandomFloatInRange(0.f, 360.f);
		}

		m_isMove = true;
		m_isShooting = false;
	}

	//-------------------------------------------------------------------------------------------
	m_orientationDegrees = GetTurnedTowardDegrees(m_orientationDegrees, m_targetAngle, LEO_MAX_TURN_SPEED * deltaSeconds);
	if(m_isMove)
		m_velocity = GetForwardVector() * LEO_MAX_MOVE_SPEED;
	else
		m_velocity = Vec2(0.f, 0.f);

	m_position += m_velocity * deltaSeconds;

	//-------------------------------------------------------------------------------------------
	if (m_isShooting) {
		m_shootTimer += deltaSeconds;
		if (m_shootTimer >= m_shootInterval) {
			m_shootTimer = 0.f;

			SoundID shootAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyShoot.wav");
			g_engine->m_audio->StartSound(shootAudio, false, 0.6f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(1.0f, 1.2f));

			m_shootInterval = g_app->m_game->m_randomGenerator->RollRandomFloatInRange(LEO_SHOOT_INTERVAL_MIN, LEO_SHOOT_INTERVAL_MAX);
			g_app->m_game->m_curMap->SpawnNewEntity(
				ENTITY_TYPE_EVIL_BULLET,
				m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * (m_physicsRadius + 0.5f),
				m_orientationDegrees
			);
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Leo::Render() const {
	if (m_isGarbage) return;

	Vertex m_worldMesh[m_vertexNum];
	for (int i = 0; i < m_vertexNum; i++)
	{
		m_worldMesh[i] = m_localMesh[i];
	}
	TransformPartialVertexArrayXY3D(0, m_vertexNum, m_worldMesh, 10.f, m_orientationDegrees, m_position);

	Texture* LeoBodyTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyTank4.png");
	g_engine->m_renderer->BindTexture(LeoBodyTex);
	g_engine->m_renderer->DrawVertexArray(m_vertexNum, m_worldMesh);
}

//-----------------------------------------------------------------------------------------------
void Leo::Die() {
	SoundID diedAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyDied.wav");
	g_engine->m_audio->StartSound(diedAudio, false, 1.0f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(0.8f, 1.1f));

	m_isDead = true;
}

//---------------------------------------------------------------------------------------------------
void Leo::RenderDebugInfo() const {

	DrawCircle(m_position, m_cosmeticRadius, m_debugCosmeticCircleColor, m_debugLineThickness);
	DrawCircle(m_position, m_physicsRadius, m_debugPhysicsCircleColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector() * 5.f, m_debugForwardDirectionColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector().GetRotatedBy90Degrees() * 5.f, m_debugRightDirectionColor, m_debugLineThickness);

	DrawLine(m_position, m_raycastResult.m_impactPos, Rgba8(200, 200, 200, 255), m_debugLineThickness);
	DrawDisc(m_raycastResult.m_impactPos, 0.5f, Rgba8(200, 200, 200, 255), Rgba8(200, 200, 200, 255));

	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_targetAngle) * m_physicsRadius,
		m_position + Vec2::MakeFromPolarDegrees(m_targetAngle) * (m_physicsRadius + 2.f),
		Rgba8(0, 0, 255, 128), m_debugLineThickness * 2.f);
	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * m_physicsRadius,
		m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * (m_physicsRadius + 2.f),
		Rgba8(0, 0, 255, 128), m_debugLineThickness * 2.f);
}

//-----------------------------------------------------------------------------------------------
void Leo::GetDamage(int damage) {
	SoundID hitAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyHit.wav");
	g_engine->m_audio->StartSound(hitAudio, false, 0.6f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(0.8f, 1.1f));

	m_health -= damage;
}