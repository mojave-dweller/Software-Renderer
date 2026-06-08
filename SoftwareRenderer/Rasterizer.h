#pragma once
#include "SRMath.h"
#include "Texture.h"

void drawLine(std::vector<uint32_t>&, int, int, int, int, uint32_t);
Vec3 barycentricCoords(Vec2, Vec2, Vec2, Vec2);
void drawTriangle(std::vector<uint32_t>&, std::vector<float>&, Vertex, Vertex, Vertex, Texture);
Vec4 transformToClipSpace(const Vertex&, const Mat4&);
Vertex clipSpaceToScreen(const Vec4&, const Vec2&);
void clipAndDrawTriangle(std::vector<uint32_t>&, std::vector<float>&, 
							const Vertex&, const Vertex&, const Vertex&, 
							const Mat4&, const Texture&);
bool isBackFacing(const Vertex&, const Vertex&, const Vertex&);