#pragma once
#include "Game/Entity.hpp"
#include "Engine/Renderer/SpriteAnimDefinition.hpp"

//-----------------------------------------------------------------------------------------------
class Explosions : public Entity {
public:
	Explosions(Vec2 startPos, float startOrientation, Map* map, float duration, float scale);
	~Explosions();
	void Update( float deltaSeconds ) override;
	void Render() const override;
	void Die() override;

	void RenderDebugInfo() const override;
	void GetDamage(int damage) override;

private:
	SpriteAnimDefinition* m_explosionAnimDef = nullptr;
	float m_duration = 1.f;
	float m_currentPlayTime = 0.f;
	float m_scale = 1.f;
};