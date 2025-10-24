#include "Game/Player.hpp"

#include "Engine/Core/Vertex.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
Player::Player(Game* game, Vec2 startPos) : Entity(game, startPos) {
	m_physicsRadius = PLAYER_PHYSICS_RADIUS;
	m_cosmeticRadius = PLAYER_COSMETIC_RADIUS;

	//-------------------------------------------------------------------------------------------
	m_localMesh = new Vertex[m_vertexNum];
	m_localMesh[0] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(0, 0, 0, 255), Vec2(0, 0));
	m_localMesh[1] = Vertex(Vec3(0.5f, 0.5f, 0.f), Rgba8(0, 255, 0, 255), Vec2(0, 0));
	m_localMesh[2] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 0, 255), Vec2(0, 0));

	m_localMesh[3] = Vertex(Vec3(-0.5f, 0.5f, 0.f), Rgba8(0, 0, 0, 255), Vec2(0, 0));
	m_localMesh[4] = Vertex(Vec3(0.5f, -0.5f, 0.f), Rgba8(255, 255, 0, 255), Vec2(0, 0));
	m_localMesh[5] = Vertex(Vec3(-0.5f, -0.5f, 0.f), Rgba8(255, 0, 0, 255), Vec2(0, 0));


	m_localMesh[6] = Vertex(Vec3(-0.25f, 0.25f, 0.f), Rgba8(0, 0, 0, 255), Vec2(0, 0));
	m_localMesh[7] = Vertex(Vec3(0.25f, 0.25f, 0.f), Rgba8(0, 255, 0, 255), Vec2(0, 0));
	m_localMesh[8] = Vertex(Vec3(0.25f, -0.25f, 0.f), Rgba8(255, 255, 0, 255), Vec2(0, 0));

	m_localMesh[9] = Vertex(Vec3(-0.25f, 0.25f, 0.f), Rgba8(0, 0, 0, 255), Vec2(0, 0));
	m_localMesh[10] = Vertex(Vec3(0.25f, -0.25f, 0.f), Rgba8(255, 255, 0, 255), Vec2(0, 0));
	m_localMesh[11] = Vertex(Vec3(-0.25f, -0.25f, 0.f), Rgba8(255, 0, 0, 255), Vec2(0, 0));

	//-------------------------------------------------------------------------------------------
	m_health = 10;
}

//-----------------------------------------------------------------------------------------------
void Player::Update(float deltaSeconds) {
	m_orientationDegrees = GetTurnedTowardDegrees(m_orientationDegrees, m_bodyTargetAngle, m_curBodyAngularSpeed * deltaSeconds);
	m_turretOrientation = GetTurnedTowardDegrees(m_orientationDegrees + m_turretOrientation, m_turretTargetAngle, m_curTurretAngularSpeed * deltaSeconds);
	m_turretOrientation -= m_orientationDegrees;

	m_velocity = GetForwardVector() * m_curBodySpeed;
	m_position += m_velocity * deltaSeconds;
}

//-----------------------------------------------------------------------------------------------
void Player::Render() const {
	Vertex m_worldMesh[m_vertexNum];
	for (int i = 0; i < m_vertexNum; i++)
	{
		m_worldMesh[i] = m_localMesh[i];
	}
	TransformPartialVertexArrayXY3D(0, m_vertexNum / 2, m_worldMesh, 10.f, m_orientationDegrees, m_position); 
	TransformPartialVertexArrayXY3D(m_vertexNum / 2, m_vertexNum, m_worldMesh, 10.f, m_orientationDegrees + m_turretOrientation, m_position);
	g_engine->m_renderer->DrawVertexArray(m_vertexNum, m_worldMesh);
}

//-----------------------------------------------------------------------------------------------
void Player::Die() {

}