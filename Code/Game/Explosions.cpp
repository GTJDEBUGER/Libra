#include "Game/Explosions.hpp"
#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/OBB2.hpp"
#include <vector>
//-----------------------------------------------------------------------------------------------
Explosions::Explosions(Vec2 startPos, float startOrientation, Map* map, float duration, float scale)
	: Entity(startPos, startOrientation, map), m_duration(duration), m_scale(scale)
{
	m_type = ENTITY_TYPE_NEUTUAL_EXPLOSION;
	m_faction = ENTITY_FACTION_NEUTRAL;
	m_isPushedByEntities = false;
	m_doesPushEntities = false;
	m_isPushedByWalls = false;
	m_isHitByBullets = false;
	m_physicsRadius = 0.f;
	m_cosmeticRadius = 0.f;
	m_explosionAnimDef = g_app->m_explosionAnimDef;
}

//-----------------------------------------------------------------------------------------------
Explosions::~Explosions()
{
}

//-----------------------------------------------------------------------------------------------
void Explosions::Update( float deltaSeconds )
{
	m_currentPlayTime += deltaSeconds;
	if (m_currentPlayTime >= m_duration) {
		m_isGarbage = true;
		return;
	}
}

//-----------------------------------------------------------------------------------------------
void Explosions::Render() const
{
	if (m_isGarbage) return;

	float animFraction = m_currentPlayTime / m_duration;
	SpriteDefinition currentFrame = m_explosionAnimDef->GetSpriteDefAtFraction(animFraction);

	std::vector<Vertex> quadVerts;
	AddVertexsForOBB2D(
		quadVerts, 
		OBB2(
			m_position,
			Vec2::MakeFromPolarDegrees(m_orientationDegrees),
			Vec2(m_scale * 0.5f, m_scale * 0.5f)
		),
		Rgba8(255, 255, 255, 255),
		currentFrame.GetUvs()
	);
	g_engine->m_renderer->SetBlendMode(BlendMode::ADDITIVE);
	g_engine->m_renderer->BindTexture(&(currentFrame.GetTexture()));
	g_engine->m_renderer->DrawVertexArray(static_cast<int>(quadVerts.size()), quadVerts.data());
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
}

//-----------------------------------------------------------------------------------------------
void Explosions::Die()
{
	m_isDead = true;
}

//-----------------------------------------------------------------------------------------------
void Explosions::RenderDebugInfo() const
{
	DrawWiredOBB(
		m_position,
		Vec2::MakeFromPolarDegrees(m_orientationDegrees),
		Vec2(m_scale*0.5f, m_scale*0.5f),
		m_debugCosmeticCircleColor,
		m_debugLineThickness
	);
}

//-----------------------------------------------------------------------------------------------
void Explosions::GetDamage([[maybe_unused]]int damage)
{
	//No damage
}