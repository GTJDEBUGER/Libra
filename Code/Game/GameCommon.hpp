#pragma once
//Debug related setting
constexpr int   DEBUG_DRAWRING_SUBDIVISION   = 32;
constexpr float DEBUG_SLOWDOWN_TIMESCALE     = 0.1f;
constexpr float DEBUG_SPEEDUP_TIMESCALE      = 4.f;
//World camera related setting
constexpr float WORLD_SIZE_X                 = 500.f;
constexpr float WORLD_SIZE_Y                 = 500.f;
constexpr float WORLD_CENTER_X               = WORLD_SIZE_X / 2.f;
constexpr float WORLD_CENTER_Y               = WORLD_SIZE_Y / 2.f;
constexpr float VIEW_RATIO                   = 2.f;
//Screen camera related setting
constexpr float SCREEN_SIZE_X                = 1600.f;
constexpr float SCREEN_SIZE_Y                = 800.f;
constexpr float SCREEN_CENTER_X              = SCREEN_SIZE_X / 2.f;
constexpr float SCREEN_CENTER_Y              = SCREEN_SIZE_Y / 2.f;
//Camera shake related setting
constexpr float CAMERA_SHAKE_MAX_AMP         = 10.f;
constexpr float CAMERA_SHAKE_DECAYSPEED      = 5.f;
//Player related setting
constexpr float PLAYER_COSMETIC_RADIUS       = 5.f;
constexpr float PLAYER_PHYSICS_RADIUS        = 3.f;
constexpr float PLAYER_MAX_MOVE_SPEED        = 30.f;
constexpr float PLAYER_MAX_TURN_SPEED        = 180.f;
constexpr float PLAYER_TURRET_MAX_TURN_SPEED = 360.f;
//Tilemap related setting
constexpr float TILE_SIZE                    = 10.f;
constexpr float TILE_RAYCAST_OFFSET          = 0.01f;
constexpr int   MAP_WIDTH                    = 50;
constexpr int   MAP_HEIGHT                   = 50;

struct Vertex;
struct Vec2;
struct Rgba8;

void DrawLine(Vec2 startPosition, Vec2 endPosition, Rgba8 lineCOlor, float thickness);
void DrawCircle(Vec2 centre, float radius, Rgba8 ringColor, float thickness);
void DrawDisc(Vec2 centre, float radius, Rgba8 outerColor, Rgba8 innerColor);
void DrawAABB(Vec2 buttomLeft, Vec2 topRight, Rgba8 leftColor, Rgba8 rightColor, Rgba8 centerColor);
void TransformVertexArrayShine(int numVerts, Vertex* verts, float uniformScaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY, float time);
void TransformVertexArrayScaleNoneUniform(int numVerts, Vertex* verts, Vec2 scaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY);
void TransformPartialVertexArrayXY3D(int beginVertIndex, int endVertIndex, Vertex* verts, float uniformScaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY);