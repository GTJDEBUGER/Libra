#pragma once
//Debug related setting
constexpr int   DEBUG_DRAWRING_SUBDIVISION            = 32;
constexpr float DEBUG_SLOWDOWN_TIMESCALE              = 0.1f;
constexpr float DEBUG_SPEEDUP_TIMESCALE               = 4.f;
//World camera related setting				          
constexpr float WORLD_SIZE_X                          = 500.f;
constexpr float WORLD_SIZE_Y                          = 500.f;
constexpr float WORLD_CENTER_X                        = WORLD_SIZE_X / 2.f;
constexpr float WORLD_CENTER_Y                        = WORLD_SIZE_Y / 2.f;
constexpr float VIEW_RATIO                            = 2.f;
//Screen camera related setting				          
constexpr float SCREEN_SIZE_X                         = 1600.f;
constexpr float SCREEN_SIZE_Y                         = 800.f;
constexpr float SCREEN_CENTER_X                       = SCREEN_SIZE_X / 2.f;
constexpr float SCREEN_CENTER_Y                       = SCREEN_SIZE_Y / 2.f;
//Camera shake related setting				          
constexpr float CAMERA_SHAKE_MAX_AMP                  = 10.f;
constexpr float CAMERA_SHAKE_DECAYSPEED               = 5.f;
//Player related setting					          
constexpr float PLAYER_COSMETIC_RADIUS                = 4.f;
constexpr float PLAYER_PHYSICS_RADIUS                 = 3.25f;
constexpr float PLAYER_MAX_MOVE_SPEED                 = 30.f;
constexpr float PLAYER_MAX_TURN_SPEED                 = 180.f;
constexpr float PLAYER_TURRET_MAX_TURN_SPEED          = 360.f;
constexpr float PLAYER_SHOOT_INTERVAL                 = 0.1f;
constexpr float PLAYER_SHOOT_OFFSET                   = 0.25f;
//Scorpio related setting					          
constexpr float SCORPIO_COSMETIC_RADIUS               = 4.5f;
constexpr float SCORPIO_PHYSICS_RADIUS                = 3.75f;
constexpr float SCORPIO_MAX_TURN_SPEED                = 90.f;
constexpr float SCORPIO_SHOOT_INTERVAL                = 0.3f;
constexpr float SCORPIO_SHOOT_VIEW_RANGE              = 5.f;
constexpr float SCORPIO_MAX_INDICATE_DISTANCE         = 50.f;
constexpr float SCORPIO_INDICATE_THICKNESS            = 0.5f;
//Leo related setting					  	          
constexpr float LEO_COSMETIC_RADIUS                   = 4.5f;
constexpr float LEO_PHYSICS_RADIUS                    = 3.25f;
constexpr float LEO_MAX_MOVE_SPEED                    = 10.f;
constexpr float LEO_MAX_TURN_SPEED                    = 90.f;
constexpr float LEO_TURN_VIEW_RANGE                   = 45.f;
constexpr float LEO_SHOOT_INTERVAL_MIN                = 1.0f;
constexpr float LEO_SHOOT_INTERVAL_MAX                = 1.3f;
constexpr float LEO_SHOOT_VIEW_RANGE                  = 5.f;
constexpr float LEO_RANDOM_ORIENTATION_INTERVAL_MIN   = 1.f;
constexpr float LEO_RANDOM_ORIENTATION_INTERVAL_MAX   = 3.f;
//Aries related setting					  	        
constexpr float ARIES_COSMETIC_RADIUS                 = 4.5f;
constexpr float ARIES_PHYSICS_RADIUS                  = 3.25f;
constexpr float ARIES_MAX_MOVE_SPEED                  = 10.f;
constexpr float ARIES_MAX_TURN_SPEED                  = 90.f;
constexpr float ARIES_TURN_VIEW_RANGE                 = 45.f;
constexpr float ARIES_RANDOM_ORIENTATION_INTERVAL_MIN = 1.f;
constexpr float ARIES_RANDOM_ORIENTATION_INTERVAL_MAX = 3.f;
constexpr float ARIES_SHIELD_RANGE                    = 90.f;
constexpr float ARIES_SHIELD_OFFSET					  = 0.75f;
//Bullet or Bolt related setting
constexpr float BULLET_COSMETIC_RADIUS                = 1.f;
constexpr float BULLET_PHYSICS_RADIUS                 = 0.75f;
constexpr float BULLET_GOOD_SPEED                     = 50.f;
constexpr float BULLET_EVIL_SPEED                     = 50.f;
constexpr float BULLET_GOOD_RANDOM_SPREAD             = 5.f;
constexpr float BOLT_COSMETIC_RADIUS                  = 1.f;
constexpr float BOLT_PHYSICS_RADIUS                   = 0.75f;
constexpr float BOLT_GOOD_SPEED                       = 50.f;
constexpr float BOLT_EVIL_SPEED                       = 50.f;
//Tilemap related setting					          
constexpr float TILE_SIZE                             = 10.f;
constexpr float TILE_RAYCAST_STEP                     = 0.01f;
//Game related setting						          
constexpr int   GAME_MAX_MAPS                         = 3;
constexpr float GAME_GAMEOVER_DELAY                   = 3.f;

struct Vertex;
struct Vec2;
struct Rgba8;

void DrawLine(Vec2 startPosition, Vec2 endPosition, Rgba8 lineCOlor, float thickness);
void DrawGradientLine(Vec2 startPosition, Vec2 endPosition, Rgba8 startColor, Rgba8 endColor, float thickness);
void DrawArc(Vec2 arcTip, Vec2 fwdDirection, float arcAngle, Rgba8 leftColor, Rgba8 fwdColor, Rgba8 rightColor, float thickness);
void DrawCircle(Vec2 centre, float radius, Rgba8 ringColor, float thickness);
void DrawDisc(Vec2 centre, float radius, Rgba8 outerColor, Rgba8 innerColor);
void DrawOrientedSector(Vec2 tip, float fwdDegrees, float apertureDegree, float sectionRadius, Rgba8 tipColor, Rgba8 edgeColor);
void DrawAABB(Vec2 buttomLeft, Vec2 topRight, Rgba8 leftColor, Rgba8 rightColor, Rgba8 centerColor);
void DrawOBB(Vec2 const& center, Vec2 const& iBiasisNormal, Vec2 const& halfDimensions, Rgba8 startColor, Rgba8 endColor, Rgba8 centerColor);
void TransformVertexArrayShine(int numVerts, Vertex* verts, float uniformScaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY, float time);
void TransformVertexArrayScaleNoneUniform(int numVerts, Vertex* verts, Vec2 scaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY);
void TransformPartialVertexArrayXY3D(int beginVertIndex, int endVertIndex, Vertex* verts, float uniformScaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY);