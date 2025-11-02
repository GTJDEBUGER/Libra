#include "Game/Entity.hpp"
#include "Game/GameCommon.hpp"
#include "Game/App.hpp"
#include "Game/Game.hpp"

#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
Entity ::Entity(Vec2 startPos, float startOrientation) : 
	m_position(startPos)
	, m_orientationDegrees(startOrientation) {
}

//-----------------------------------------------------------------------------------------------
Entity::~Entity() {
}

//-----------------------------------------------------------------------------------------------
bool Entity::IsOffWorld() const {
	if (m_position.x + m_cosmeticRadius < 0 || m_position.x - m_cosmeticRadius > WORLD_SIZE_X ||
		m_position.y + m_cosmeticRadius < 0 || m_position.y - m_cosmeticRadius > WORLD_SIZE_Y) {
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
		m_position.x = WORLD_SIZE_X;
		return true;
	}
	
	if (m_position.x >= WORLD_SIZE_X) {
		m_position.x = 0;
		return true;
	}

	if (m_position.y <= 0) {
		m_position.y = WORLD_SIZE_Y;
		return true;
	}
	
	if (m_position.y >= WORLD_SIZE_Y) {
		m_position.y = 0;
		return true;
	}

	return false;
}
