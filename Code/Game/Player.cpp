#include "Game/Player.hpp"
#include "Game/Game.hpp"
#include "Game/App.hpp"
#include "Game/Map.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Core/EngineCommon.hpp"

//-----------------------------------------------------------------------------------------------
Player::Player(Vec2 startPos, float startOrientation, Map* map) : Entity(startPos, startOrientation, map) {
	m_type = ENTITY_TYPE_GOOD_PLAYER;
	m_faction = ENTITY_FACTION_GOOD; 
	m_physicsRadius = g_gameConfigBlackboard.GetValue("playerPhysicsRadius", 0.f);
	m_cosmeticRadius = g_gameConfigBlackboard.GetValue("playerCosmeticRadius", 0.f);
	m_doesPushEntities = true;
	m_isPushedByEntities = true;
	m_isPushedByWalls = true;
	m_isHitByBullets = true;
	m_health = 10;
	m_maxHealth = m_health;
	m_shootInterval = g_gameConfigBlackboard.GetValue("playerShootInterval", 0.f);
	m_fireInterval = g_gameConfigBlackboard.GetValue("playerFireInterval", 0.f);

	//-------------------------------------------------------------------------------------------
	m_localMesh = new Vertex[m_vertexNum];
	m_localMesh[0] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[1] = Vertex(Vec3(0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 1));
	m_localMesh[2] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));

	m_localMesh[3] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[4] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));
	m_localMesh[5] = Vertex(Vec3(-0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 0));


	m_localMesh[6] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255,255, 255), Vec2(0, 1));
	m_localMesh[7] = Vertex(Vec3(0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 1));
	m_localMesh[8] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));

	m_localMesh[9] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[10] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));
	m_localMesh[11] = Vertex(Vec3(-0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 0));
}

//-----------------------------------------------------------------------------------------------
void Player::Update(float deltaSeconds) {
	if (m_isDisable) {
		m_gameOverTimer += deltaSeconds;
		if(m_gameOverTimer >= g_app->m_game->m_cloaseDelay) {
			g_app->m_game->SetNextGameState(GAME_GAMEOVER_MODE);
		}
		return;
	}

	if(m_health <= 0) {
		Die();
		m_isDisable = true;
		return;
	}

	m_orientationDegrees = GetTurnedTowardDegrees(m_orientationDegrees, m_bodyTargetAngle, m_curBodyAngularSpeed * deltaSeconds);
	m_turretOrientation = GetTurnedTowardDegrees(m_orientationDegrees + m_turretOrientation, m_turretTargetAngle, m_curTurretAngularSpeed * deltaSeconds);
	m_turretOrientation -= m_orientationDegrees;

	m_velocity = GetForwardVector() * m_curBodySpeed;
	m_position += m_velocity * deltaSeconds;

	if (m_isShooting) {
		m_shootTimer += deltaSeconds;
		if (m_shootTimer >= m_shootInterval) {
			m_shootTimer = 0.f;

			SoundID shootAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/PlayerShootNormal.ogg");
			g_engine->m_audio->StartSound(shootAudio, false, 1.0f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(1.0f, 1.1f));

			Vec2 shootPos = m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees + m_turretOrientation) * (m_physicsRadius + g_gameConfigBlackboard.GetValue("playerShootOffset", 0.f));
			g_app->m_game->m_curMap->SpawnNewEntity(
				ENTITY_TYPE_GOOD_BULLET,
				shootPos,
				m_orientationDegrees + m_turretOrientation
			);

			m_map->SpawnNewEntity(
				ENTITY_TYPE_NEUTUAL_EXPLOSION,
				shootPos,
				m_map->m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f),
				nullptr,
				0.25f,
				1.5f
			);
		}
	}

	if (m_isFire) {
		m_fireTimer += deltaSeconds;
		if (m_fireTimer >= m_fireInterval) {
			m_fireTimer = 0.f;

			SoundID fireAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/PlayerShootNormal.ogg");
			g_engine->m_audio->StartSound(fireAudio, false, 1.0f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(1.0f, 1.1f));

			Vec2 firePos = m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees + m_turretOrientation) * (m_physicsRadius + g_gameConfigBlackboard.GetValue("playerShootOffset", 0.f));
			g_app->m_game->m_curMap->SpawnNewEntity(
				ENTITY_TYPE_GOOD_FIRE,
				firePos,
				m_orientationDegrees + m_turretOrientation
			);
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Player::Render() const {
	if (m_isDisable) return;

	Vertex m_worldMesh[m_vertexNum];
	for (int i = 0; i < m_vertexNum; i++)
	{
		m_worldMesh[i] = m_localMesh[i];
	}
	TransformPartialVertexArrayXY3D(0, m_vertexNum / 2, m_worldMesh, m_scale, m_orientationDegrees, m_position); 
	TransformPartialVertexArrayXY3D(m_vertexNum / 2, m_vertexNum, m_worldMesh, m_scale, m_orientationDegrees + m_turretOrientation, m_position);

	Texture* playerBodyTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/PlayerTankBase.png");
	std::vector<Vertex> playerVerts;
	for (int i = 0; i < m_vertexNum / 2; i++) {
		playerVerts.push_back(m_worldMesh[i]);
	}
	g_engine->m_renderer->BindTexture(playerBodyTex);
	g_engine->m_renderer->DrawVertexArray(playerVerts);

	Texture* playerTurretTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/PlayerTankTop.png");
	playerVerts.clear();
	for (int i = m_vertexNum / 2; i < m_vertexNum; i++) {
		playerVerts.push_back(m_worldMesh[i]);
	}
	g_engine->m_renderer->BindTexture(playerTurretTex);
	g_engine->m_renderer->DrawVertexArray(playerVerts);

	if(m_isNoClip)
		DrawCircle(m_position, m_physicsRadius * 1.2f, Rgba8(0, 0, 0, 255), m_debugLineThickness);
	if (m_isInvincible)
		DrawCircle(m_position, m_physicsRadius * 1.4f, Rgba8(255, 255, 255, 255), m_debugLineThickness);
}

//-----------------------------------------------------------------------------------------------
void Player::Die() {
	m_map->SpawnNewEntity(
		ENTITY_TYPE_NEUTUAL_EXPLOSION, 
		m_position, 
		m_map->m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f), 
		nullptr,
		1.f,
		15.f
	);

	m_gameOverTimer = 0.f;
}

//---------------------------------------------------------------------------------------------------
void Player::RenderDebugInfo() const {
	DrawCircle(m_position, m_cosmeticRadius, m_debugCosmeticCircleColor, m_debugLineThickness);
	DrawCircle(m_position, m_physicsRadius, m_debugPhysicsCircleColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector() * 5.f, m_debugForwardDirectionColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector().GetRotatedBy90Degrees() * 5.f, m_debugRightDirectionColor, m_debugLineThickness);

	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_bodyTargetAngle) * m_cosmeticRadius, 
		     m_position + Vec2::MakeFromPolarDegrees(m_bodyTargetAngle) * (m_cosmeticRadius + 2.f), 
			 Rgba8(255,0,0,128), m_debugLineThickness * 2.f);
	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * m_cosmeticRadius,
			 m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * (m_cosmeticRadius + 2.f),
			 Rgba8(255, 0, 0, 128), m_debugLineThickness * 2.f);

	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_turretTargetAngle) * m_physicsRadius,
		m_position + Vec2::MakeFromPolarDegrees(m_turretTargetAngle) * (m_physicsRadius + 2.f),
		Rgba8(0, 0, 255, 128), m_debugLineThickness * 2.f);
	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees + m_turretOrientation) * m_physicsRadius,
		m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees + m_turretOrientation) * (m_physicsRadius + 2.f),
		Rgba8(0, 0, 255, 128), m_debugLineThickness * 2.f);

	DrawLine(m_position, m_position + m_velocity, m_debugVelocityColor, m_debugLineThickness);
}

//-----------------------------------------------------------------------------------------------
void Player::GetDamage(int damage) {
	if (m_isInvincible) return;

	SoundID hitAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/PlayerHit.wav");
	g_engine->m_audio->StartSound(hitAudio, false, 0.6f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(0.8f, 1.0f));
	m_health -= damage;
}

//-----------------------------------------------------------------------------------------------
void Player::Respawn() {
	m_health = 10;
	m_isDisable = false;
}