#include "Game/Capricorn.hpp"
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
Capricorn::Capricorn(Vec2 startPos, float startOrientation, Map* map) : Entity(startPos, startOrientation, map) {
	m_type = ENTITY_TYPE_EVIL_CAPRICORN;
	m_faction = ENTITY_FACTION_EVIL;
	m_physicsRadius = g_gameConfigBlackboard.GetValue("capricornPhysicsRadius", 0.f);
	m_cosmeticRadius = g_gameConfigBlackboard.GetValue("capricornCosmeticRadius", 0.f);
	m_doesPushEntities = true;
	m_isPushedByEntities = true;
	m_isPushedByWalls = true;
	m_isHitByBullets = true;
	m_health = 10;
	m_maxHealth = m_health;
	m_shootIntervalMin = g_gameConfigBlackboard.GetValue("capricornShootIntervalMin", 0.f);
	m_shootIntervalMax = g_gameConfigBlackboard.GetValue("capricornShootIntervalMax", 1.f);
	m_shootInterval = m_shootIntervalMin;
	m_shootViewRange = g_gameConfigBlackboard.GetValue("capricornShootViewRange", 0.f);
	m_maxTurnSpeed = g_gameConfigBlackboard.GetValue("capricornMaxTurnSpeed", 0.f);
	m_turnViewRange = g_gameConfigBlackboard.GetValue("capricornTurnViewRange", 0.f);
	m_maxMoveSpeed = g_gameConfigBlackboard.GetValue("capricornMaxMoveSpeed", 0.f);
	m_toTargetDistance = new TileHeatMap(m_map->m_config->dimentions);
	m_targetCoords = m_map->GetRandomNoneSolidPos();
	m_map->PopulateDijkstraMap(*m_toTargetDistance, m_targetCoords, 999.f, true, true);
	m_nextPos = m_position;
	m_canSwim = true;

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
Capricorn::~Capricorn() {
	delete m_toTargetDistance;
	m_toTargetDistance = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Capricorn::Update(float deltaSeconds) {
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
			m_targetCoords = (m_map->m_player->m_position / m_map->m_tileSize).GetIntVec2();
			m_map->PopulateDijkstraMap(*m_toTargetDistance, m_targetCoords, 999.f, false, true);
			m_nextPos = GetNextTilePos();
		}
		else {
			m_canSeePlayer = false;
		}
	}
	else {
		m_canSeePlayer = false;
	}


	//-------------------------------------------------------------------------------------------
	m_targetAngle = (m_nextPos - m_position).GetOrientationDegrees();
	if (m_canSeePlayer) {
		if (abs(m_orientationDegrees - m_toPlayer.GetOrientationDegrees()) < m_shootViewRange) {
			m_isShooting = true;
		}
		else {
			m_isShooting = false;
		}
	}
	else {
		m_isShooting = false;
	}		
	
	if (abs(m_orientationDegrees - m_targetAngle) < m_turnViewRange) {
		m_isMove = true;
	}
	else {
		m_isMove = false;
	}

	//-------------------------------------------------------------------------------------------
	m_orientationDegrees = GetTurnedTowardDegrees(m_orientationDegrees, m_targetAngle, m_maxTurnSpeed * deltaSeconds);
	if (m_isMove) {
		m_velocity = GetForwardVector() * m_maxMoveSpeed;
	}
	else {
		m_velocity = Vec2(0.f, 0.f);
	}

	m_position += m_velocity * deltaSeconds;

	if (IsPointInsideDisc2D(m_nextPos, m_position, m_physicsRadius)) {
		if (!m_canSeePlayer && (m_position / m_map->m_tileSize).GetIntVec2() == m_targetCoords) {
			m_targetCoords = m_map->GetRandomNoneSolidPos();
			m_map->PopulateDijkstraMap(*m_toTargetDistance, m_targetCoords, 999.f, false, true);
		}
		m_nextPos = GetNextTilePos();
	}
	//-------------------------------------------------------------------------------------------
	if (m_isShooting) {
		m_shootTimer += deltaSeconds;
		if (m_shootTimer >= m_shootInterval) {
			m_shootTimer = 0.f;

			SoundID shootAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyShoot.wav");
			g_engine->m_audio->StartSound(shootAudio, false, 0.6f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(1.0f, 1.2f));

			m_shootInterval = g_app->m_game->m_randomGenerator->RollRandomFloatInRange(
				m_shootIntervalMin,
				m_shootIntervalMax
			);
			g_app->m_game->m_curMap->SpawnNewEntity(
				ENTITY_TYPE_EVIL_MISSILE,
				m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * (m_physicsRadius + 0.5f),
				m_orientationDegrees,
				m_map->m_player
			);
		}
	}
}

//-----------------------------------------------------------------------------------------------
void Capricorn::Render() const {
	if (m_isGarbage) return;

	Vertex m_worldMesh[m_vertexNum];
	for (int i = 0; i < m_vertexNum; i++)
	{
		m_worldMesh[i] = m_localMesh[i];
	}
	TransformPartialVertexArrayXY3D(0, m_vertexNum, m_worldMesh, 10.f, m_orientationDegrees, m_position);

	Texture* CapricornBodyTex = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/EnemyTank3.png");
	g_engine->m_renderer->BindTexture(CapricornBodyTex);
	g_engine->m_renderer->DrawVertexArray(m_vertexNum, m_worldMesh);
}

//-----------------------------------------------------------------------------------------------
void Capricorn::Die() {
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
void Capricorn::RenderDebugInfo() const {

	DrawCircle(m_position, m_cosmeticRadius, m_debugCosmeticCircleColor, m_debugLineThickness);
	DrawCircle(m_position, m_physicsRadius, m_debugPhysicsCircleColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector() * 5.f, m_debugForwardDirectionColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector().GetRotatedBy90Degrees() * 5.f, m_debugRightDirectionColor, m_debugLineThickness);

	if (g_app->m_heatMapDrawIndex > 0 && m_map->m_entityListsByFaction[ENTITY_FACTION_EVIL][g_app->m_heatMapDrawIndex - 1] == this) {
		DrawCircle((m_targetCoords.GetVec2() + Vec2(0.5f, 0.5f)) * m_map->m_tileSize, 5.f, Rgba8(255, 255, 255, 255), m_debugLineThickness);

		Vec2 startWorldPos;
		Vec2 endWorldPos;
		for (int i = 1; i < m_targetToMePath.size(); i++) {
			startWorldPos = (m_targetToMePath[i - 1].GetVec2() + Vec2(0.5f, 0.5f)) * m_map->m_tileSize;
			endWorldPos = (m_targetToMePath[i].GetVec2() + Vec2(0.5f, 0.5f)) * m_map->m_tileSize;
			DrawLine(startWorldPos, endWorldPos, Rgba8(50, 50, 50, 255), m_debugLineThickness);
			DrawDisc(startWorldPos, 0.5f, Rgba8(50, 50, 50, 255), Rgba8(100, 100, 100, 255));
		}
		if (endWorldPos != Vec2())
			DrawLine(endWorldPos, m_nextPos, Rgba8(50, 50, 50, 255), m_debugLineThickness);

		DrawLine(m_position, m_nextPos, Rgba8(100, 100, 100, 255), m_debugLineThickness);
		DrawDisc(m_nextPos, 0.5f, Rgba8(100, 100, 100, 255), Rgba8(200, 200, 200, 255));
	}

	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_targetAngle) * m_physicsRadius,
		m_position + Vec2::MakeFromPolarDegrees(m_targetAngle) * (m_physicsRadius + 2.f),
		Rgba8(0, 0, 255, 128), m_debugLineThickness * 2.f);
	DrawLine(m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * m_physicsRadius,
		m_position + Vec2::MakeFromPolarDegrees(m_orientationDegrees) * (m_physicsRadius + 2.f),
		Rgba8(0, 0, 255, 128), m_debugLineThickness * 2.f);
}

//-----------------------------------------------------------------------------------------------
void Capricorn::GetDamage(int damage) {
	SoundID hitAudio = g_engine->m_audio->CreateOrGetSound("Data/Audio/EnemyHit.wav");
	g_engine->m_audio->StartSound(hitAudio, false, 0.6f, 0.0f, g_app->m_game->m_randomGenerator->RollRandomFloatInRange(0.8f, 1.1f));

	m_health -= damage;
}

//-----------------------------------------------------------------------------------------------
Vec2 Capricorn::GetNextTilePos() {
	m_toTargetDistance->GeneratePath(m_targetToMePath, (m_position / m_map->m_tileSize).GetIntVec2(), m_targetCoords, 999.f);

	Vec2 possibleNextPos = (m_targetToMePath[m_targetToMePath.size() - 1].GetVec2() + Vec2(0.5f, 0.5f)) * m_map->m_tileSize;
	IntVec2 curTileCoords = m_targetToMePath[m_targetToMePath.size() - 1];

	if (m_targetToMePath.size() >= 2) {
		Vec2 checkMoveDirection = (m_targetToMePath[m_targetToMePath.size() - 2].GetVec2() - m_targetToMePath[m_targetToMePath.size() - 1].GetVec2()) * m_map->m_tileSize;
		float distanceToCheck = checkMoveDirection.GetLength();
		checkMoveDirection /= distanceToCheck;

		RaycastResult2D discRayDownResult = g_app->m_game->m_curMap->RaycastVsTiles(
			m_position + checkMoveDirection.GetRotatedBy90Degrees() * m_physicsRadius * 0.8f,
			checkMoveDirection,
			distanceToCheck,
			false,
			true
		);
		RaycastResult2D discRayUpResult = g_app->m_game->m_curMap->RaycastVsTiles(
			m_position - checkMoveDirection.GetRotatedBy90Degrees() * m_physicsRadius * 0.8f,
			checkMoveDirection,
			distanceToCheck,
			false,
			true
		);

		while (!discRayDownResult.m_didImpact && !discRayUpResult.m_didImpact && m_targetToMePath.size() >= 2)
		{
			possibleNextPos = (m_targetToMePath[m_targetToMePath.size() - 1].GetVec2() + Vec2(0.5f, 0.5f)) * m_map->m_tileSize;
			m_targetToMePath.pop_back();

			if (m_targetToMePath.size() >= 2) {
				checkMoveDirection = (m_targetToMePath[m_targetToMePath.size() - 1].GetVec2() - curTileCoords.GetVec2()) * m_map->m_tileSize;
				distanceToCheck = checkMoveDirection.GetLength();
				checkMoveDirection /= distanceToCheck;

				discRayDownResult = g_app->m_game->m_curMap->RaycastVsTiles(
					m_position + checkMoveDirection.GetRotatedBy90Degrees() * m_physicsRadius * 0.8f,
					checkMoveDirection,
					distanceToCheck,
					false,
					true
				);
				discRayUpResult = g_app->m_game->m_curMap->RaycastVsTiles(
					m_position - checkMoveDirection.GetRotatedBy90Degrees() * m_physicsRadius * 0.8f,
					checkMoveDirection,
					distanceToCheck,
					false,
					true
				);
			}
		}

	}

	if (m_targetToMePath.size() == 1)
		possibleNextPos = (m_targetCoords.GetVec2() + Vec2(0.5f, 0.5f)) * m_map->m_tileSize;

	return possibleNextPos;
}