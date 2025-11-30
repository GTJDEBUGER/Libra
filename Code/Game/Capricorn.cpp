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
	m_shootIntervalMin = g_gameConfigBlackboard.GetValue("capricornShootIntervalMin", 0.f);
	m_shootIntervalMax = g_gameConfigBlackboard.GetValue("capricornShootIntervalMax", 1.f);
	m_shootInterval = m_shootIntervalMin;
	m_shootViewRange = g_gameConfigBlackboard.GetValue("capricornShootViewRange", 0.f);
	m_maxTurnSpeed = g_gameConfigBlackboard.GetValue("capricornMaxTurnSpeed", 0.f);
	m_turnViewRange = g_gameConfigBlackboard.GetValue("capricornTurnViewRange", 0.f);
	m_maxMoveSpeed = g_gameConfigBlackboard.GetValue("capricornMaxMoveSpeed", 0.f);
	m_toTargetDistance = new TileHeatMap(m_map->m_config->dimentions);
	m_targetCoords = m_map->GetRandomNoneSolidPos();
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
			m_canSeePlayer = true;
			m_targetCoords = (m_map->m_player->m_position / g_app->m_game->m_tileSize).GetIntVec2();
			m_map->PopulateDijkstraMap(*m_toTargetDistance, m_targetCoords, 999.f, false, true);
			m_nextPos = GetNextTilePos();
		}
		else {
			m_canSeePlayer = false;
			m_map->PopulateDijkstraMap(*m_toTargetDistance, m_targetCoords, 999.f, false, true);
		}
	}
	else {
		m_canSeePlayer = false;
		m_map->PopulateDijkstraMap(*m_toTargetDistance, m_targetCoords, 999.f, false, true);
	}


	//-------------------------------------------------------------------------------------------
	m_targetAngle = (m_nextPos - m_position).GetOrientationDegrees();
	if (m_canSeePlayer) {
		if (abs(m_orientationDegrees - m_targetAngle) < m_turnViewRange) {
			m_isMove = true;
		}
		else {
			m_isMove = false;
		}

		if (abs(m_orientationDegrees - m_toPlayer.GetOrientationDegrees()) < m_shootViewRange) {
			m_isShooting = true;
		}
		else {
			m_isShooting = false;
		}
	}
	else {
		if (abs(m_orientationDegrees - m_targetAngle) < m_turnViewRange) {
			m_isMove = true;
		}
		else {
			m_isMove = false;
		}
		m_isShooting = false;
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
		m_nextPos = GetNextTilePos();

		if (!m_canSeePlayer && (m_nextPos / g_app->m_game->m_tileSize).GetIntVec2() == m_targetCoords) {
			m_targetCoords = m_map->GetRandomNoneSolidPos();
		}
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

	m_isDead = true;
}

//---------------------------------------------------------------------------------------------------
void Capricorn::RenderDebugInfo() const {

	DrawCircle(m_position, m_cosmeticRadius, m_debugCosmeticCircleColor, m_debugLineThickness);
	DrawCircle(m_position, m_physicsRadius, m_debugPhysicsCircleColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector() * 5.f, m_debugForwardDirectionColor, m_debugLineThickness);
	DrawLine(m_position, m_position + GetForwardVector().GetRotatedBy90Degrees() * 5.f, m_debugRightDirectionColor, m_debugLineThickness);

	DrawLine(m_position, m_nextPos, Rgba8(100, 100, 100, 255), m_debugLineThickness);
	DrawDisc(m_nextPos, 0.5f, Rgba8(100, 100, 100, 255), Rgba8(200, 200, 200, 255));
	if (g_app->m_heatMapDrawIndex > 0 && m_map->m_entityListsByFaction[ENTITY_FACTION_EVIL][g_app->m_heatMapDrawIndex - 1] == this) {
		DrawLine(m_position, (m_targetCoords.GetVec2() + Vec2(0.5f, 0.5f)) * g_app->m_game->m_tileSize, Rgba8(255, 255, 255, 255), m_debugLineThickness);
		DrawDisc((m_targetCoords.GetVec2() + Vec2(0.5f, 0.5f)) * g_app->m_game->m_tileSize, 0.5f, Rgba8(255, 255, 255, 255), Rgba8(255, 255, 255, 255));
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
	IntVec2 curTileCoords = (m_position / g_app->m_game->m_tileSize).GetIntVec2();
	IntVec2 upTileCoords = curTileCoords + IntVec2(0, 1);
	IntVec2 downTileCoords = curTileCoords + IntVec2(0, -1);
	IntVec2 rightTileCoords = curTileCoords + IntVec2(1, 0);
	IntVec2 leftTileCoords = curTileCoords + IntVec2(-1, 0);
	float upTileVal = m_toTargetDistance->GetValueAt(upTileCoords);
	float downTileVal = m_toTargetDistance->GetValueAt(downTileCoords);
	float rightTileVal = m_toTargetDistance->GetValueAt(rightTileCoords);
	float leftTileVal = m_toTargetDistance->GetValueAt(leftTileCoords);

	IntVec2 halfOrderedBias1 = upTileVal < downTileVal ? upTileCoords : downTileCoords;
	float   halfOrderedVal1 = upTileVal < downTileVal ? upTileVal : downTileVal;
	IntVec2 halfOrderedBias2 = rightTileVal < leftTileVal ? rightTileCoords : leftTileCoords;
	float   halfOrderedVal2 = rightTileVal < leftTileVal ? rightTileVal : leftTileVal;
	IntVec2 nextCoords = halfOrderedVal1 < halfOrderedVal2 ? halfOrderedBias1 : halfOrderedBias2;
	return nextCoords.GetVec2() * g_app->m_game->m_tileSize +
		Vec2(g_app->m_game->m_tileSize * 0.5f, g_app->m_game->m_tileSize * 0.5f);
}