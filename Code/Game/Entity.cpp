#include "Game/Entity.hpp"
#include "Game/GameCommon.hpp"
#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Game/Map.hpp"

#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/TileHeatMap.hpp"

//-----------------------------------------------------------------------------------------------
Entity ::Entity(Vec2 startPos, float startOrientation, Map* m_map) : 
	m_position(startPos)
	, m_orientationDegrees(startOrientation)
	, m_map(m_map)
{
}

//-----------------------------------------------------------------------------------------------
Entity::~Entity() {
}

//-----------------------------------------------------------------------------------------------
bool Entity::IsOffWorld() const {
	if (m_position.x + m_cosmeticRadius < 0 || m_position.x - m_cosmeticRadius > g_app->m_game->m_worldSizeX ||
		m_position.y + m_cosmeticRadius < 0 || m_position.y - m_cosmeticRadius > g_app->m_game->m_worldSizeY) {
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------------------------
Vec2 Entity::GetForwardVector() const {
	return Vec2(CosDegrees(m_orientationDegrees), SinDegrees(m_orientationDegrees));
}


//----------------------------------------------------------------------------------------------
bool Entity::TeleportFromBoundary() {
	if (m_position.x <= 0) {
		m_position.x = g_app->m_game->m_worldSizeX;
		return true;
	}
	
	if (m_position.x >= g_app->m_game->m_worldSizeX) {
		m_position.x = 0;
		return true;
	}

	if (m_position.y <= 0) {
		m_position.y = g_app->m_game->m_worldSizeY;
		return true;
	}
	
	if (m_position.y >= g_app->m_game->m_worldSizeY) {
		m_position.y = 0;
		return true;
	}

	return false;
}
