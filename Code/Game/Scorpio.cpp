#include "Game/Scorpio.hpp"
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
#include "Engine/Core/EngineCommon.hpp"

//-----------------------------------------------------------------------------------------------
Scorpio::Scorpio(Vec2 startPos, float startOrientation, Map* map) : Entity(startPos, startOrientation, map) {
	m_type = ENTITY_TYPE_EVIL_SCORPIO;
	m_faction = ENTITY_FACTION_EVIL;
	m_physicsRadius = g_gameConfigBlackboard.GetValue("scorpioPhysicsRadius", 0.f);
	m_cosmeticRadius = g_gameConfigBlackboard.GetValue("scorpioCosmeticRadius", 0.f);
	m_doesPushEntities = true;
	m_isPushedByEntities = false;
	m_isPushedByWalls = true;
	m_isHitByBullets = true;
	m_health = 10;
	m_maxHealth = m_health;
	m_maxTurnSpeed = g_gameConfigBlackboard.GetValue("scorpioMaxTurnSpeed", 0.f);
	m_shootViewRange = g_gameConfigBlackboard.GetValue("scorpioShootViewRange", 0.f);
	m_shootInterval = g_gameConfigBlackboard.GetValue("scorpioShootInterval", 0.f);
	m_indicateMaxDistance = g_gameConfigBlackboard.GetValue("scorpioMaxIndicateDistance", 0.f);
	m_indicateThickness = g_gameConfigBlackboard.GetValue("scorpioIndicateThickness", 0.f);

	//-------------------------------------------------------------------------------------------
	m_localMesh = new Vertex[m_vertexNum];
	m_localMesh[0] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[1] = Vertex(Vec3(0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 1));
	m_localMesh[2] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));

	m_localMesh[3] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[4] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));
	m_localMesh[5] = Vertex(Vec3(-0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 0));


	m_localMesh[6] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[7] = Vertex(Vec3(0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 1));
	m_localMesh[8] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));

	m_localMesh[9] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 1));
	m_localMesh[10] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(1, 0));
	m_localMesh[11] = Vertex(Vec3(-0.5f, -0.5f, 0.f), Rgba8(255, 255, 255, 255), Vec2(0, 0));
}

//-----------------------------------------------------------------------------------------------
void Scorpio::Update(float deltaSeconds) {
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
			if (!m_canSeePlayer) {
				SoundID clickAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyDiscover.mp3");
				g_engine->m_audio->StartSound(clickAudio, false, 1.0f);
				g_app->m_discoverSoundCooldown = 0.1f;
			}
			m_canSeePlayer = true;
			m_turretTargetAngle = m_toPlayer.GetOrientationDegrees();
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
		m_orientationDegrees = GetTurnedTowardDegrees(m_orientationDegrees, m_turretTargetAngle, m_maxTurnSpeed * deltaSeconds);
		if (abs(m_orientationDegrees - m_toPlayer.GetOrientationDegrees())< m_shootViewRange) {
			m_isShooting = true;
		}
		else {
			m_isShooting = false;
		}
	}
	else {
		m_isShooting = false;
		m_orientationDegrees += m_maxTurnSpeed * deltaSeconds;
		if (m_orientationDegrees >= 360.f) {
			m_orientationDegrees -= 360.f;
		}
	}

	//-------------------------------------------------------------------------------------------
	if (m_isShooting) {
		m_shootTimer += deltaSeconds;
		if (m_shootTimer >= m_shootInterval) {
			m_shootTimer = 0.f;

			SoundID shootAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyShoot.wav");
			g_engine->m_audio->StartSound(shootAudio, false, 0.6f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(1.0f, 1.2f));

			g_app->m_game->m_curMap->SpawnNewEntity(
				ENTITY_TYPE_EVIL_BOLT,
				m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * (m_physicsRadius + 0.5f),
				m_orientationDegrees
			);
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Scorpio::Render() const {
	if (m_isGarbage) return;

	Vertex m_worldMesh[m_vertexNum];
	for (int i = 0; i < m_vertexNum; i++)
	{
		m_worldMesh[i] = m_localMesh[i];
	}
	TransformPartialVertexArrayXY3D(0, m_vertexNum / 2, m_worldMesh, 10.f, 0.f, m_position);
	TransformPartialVertexArrayXY3D(m_vertexNum / 2, m_vertexNum, m_worldMesh, 10.f, m_orientationDegrees, m_position);

	Texture* ScorpioBodyTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyTurretBase.png");
	std::vector<Vertex> ScorpioVerts;
	for (int i = 0; i < m_vertexNum / 2; i++) {
		ScorpioVerts.push_back(m_worldMesh[i]);
	}
	g_engine->m_renderer->BindTexture(ScorpioBodyTex);
	g_engine->m_renderer->DrawVertexArray(ScorpioVerts);

	Texture* ScorpioTurretTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyCannon.png");
	ScorpioVerts.clear();
	for (int i = m_vertexNum / 2; i < m_vertexNum; i++) {
		ScorpioVerts.push_back(m_worldMesh[i]);
	}
	g_engine->m_renderer->BindTexture(ScorpioTurretTex);
	g_engine->m_renderer->DrawVertexArray(ScorpioVerts);

	Vec2 muzzlePos = m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * (m_physicsRadius + 1.f);
	RaycastResult2D tempRaycastResult = g_app->m_game->m_curMap->RaycastVsTiles(muzzlePos, Vec2::MakeFromPolarDegrees(m_orientationDegrees), m_indicateMaxDistance);
	DrawGradientLine(
		muzzlePos,
		tempRaycastResult.m_impactPos,
		Rgba8(255, 0, 0, 255),
		Rgba8(255, 0, 0, static_cast<unsigned char>(255.f * GetClamped(1.f - ((tempRaycastResult.m_impactPos - muzzlePos).GetLength() / m_indicateMaxDistance), 0.f, 1.f))),
		m_indicateThickness
	);
}

//-----------------------------------------------------------------------------------------------
void Scorpio::Die() {
	SoundID diedAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyDied.wav");
	g_engine->m_audio->StartSound(diedAudio, false, 1.0f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(0.8f, 1.1f));
	m_map->SpawnNewEntity(
		ENTITY_TYPE_NEUTUAL_EXPLOSION,
		m_position,
		m_map->m_randomNumberGenerator->RollRandomFloatInRange(0.f, 360.f),
		nullptr,
		1.f,
		15.f
	);

	m_isDead = true;
}

//---------------------------------------------------------------------------------------------------
void Scorpio::RenderDebugInfo() const {
	DrawCircle(m_position, m_cosmeticRadius, m_debugCosmeticCircleColor, m_debugLineThickness);
	DrawCircle(m_position, m_physicsRadius, m_debugPhysicsCircleColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector() * 5.f, m_debugForwardDirectionColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector().GetRotatedBy90Degrees() * 5.f, m_debugRightDirectionColor, m_debugLineThickness);

	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_turretTargetAngle) * m_physicsRadius,
		m_position + Vec2::MakeFromPolarDegrees(m_turretTargetAngle) * (m_physicsRadius + 2.f),
		Rgba8(0, 0, 255, 128), m_debugLineThickness * 2.f);
	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * m_physicsRadius,
		m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * (m_physicsRadius + 2.f),
		Rgba8(0, 0, 255, 128), m_debugLineThickness * 2.f);
}

//-----------------------------------------------------------------------------------------------
void Scorpio::GetDamage(int damage) {
	SoundID hitAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyHit.wav");
	g_engine->m_audio->StartSound(hitAudio, false, 0.6f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(0.8f, 1.1f));

	m_health -= damage;
}