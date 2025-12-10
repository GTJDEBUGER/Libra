#pragma once
//Game related setting						          
constexpr int   GAME_MAX_MAPS                         = 4;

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
void DrawWiredAABB(Vec2 buttomLeft, Vec2 topRight, Rgba8 color, float thickness=1.f);
void DrawOBB(Vec2 const& center, Vec2 const& iBiasisNormal, Vec2 const& halfDimensions, Rgba8 startColor, Rgba8 endColor, Rgba8 centerColor);
void DrawWiredOBB(Vec2 const& center, Vec2 const& iBiasisNormal, Vec2 const& halfDimensions, Rgba8 color, float thickness = 1.f);
void TransformVertexArrayShine(int numVerts, Vertex* verts, float uniformScaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY, float time);
void TransformVertexArrayScaleNoneUniform(int numVerts, Vertex* verts, Vec2 scaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY);
void TransformPartialVertexArrayXY3D(int beginVertIndex, int endVertIndex, Vertex* verts, float uniformScaleXY, float rotationDegreesAboutZ, Vec2 const& translationXY);