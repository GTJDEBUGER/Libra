#pragma once
#include "Game/Entity.hpp"

//-----------------------------------------------------------------------------------------------
class Bullet : public Entity{
	public:
	Bullet(Vec2 const& position, float orientation, Map* map, EntityType bulletType, Entity* trackTarget=nullptr);
	~Bullet() override = default;

	void Update(float deltaSeconds) override;
	void Render() const override;
	void Die() override;

	void RenderDebugInfo() const override;
	void GetDamage(int damage) override;

public:
	static const int m_vertexNum    = 6;
	float            m_bulletSpread;
	float            m_speed        = 0.f;
	Entity*          m_trackTarget  = nullptr;
};