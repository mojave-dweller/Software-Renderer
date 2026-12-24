#include <vector>
#include <algorithm>
#include "Rasterizer.h"
#include "Renderer.h"

// barycentricCoords handles filling every pixel inside of a triangle
// We take vertices and use them to test if it's inside a triangle
Vec3 barycentricCoords(Vec2 vertexA, Vec2 vertexB, Vec2 vertexC, Vec2 point) {
    // get our direction vectors
    Vec2 vecAtoB = { vertexB.x - vertexA.x, vertexB.y - vertexA.y };
    Vec2 vecAtoC = { vertexC.x - vertexA.x, vertexC.y - vertexA.y };
    Vec2 vecAtoPoint{ point.x - vertexA.x, point.y - vertexA.y };

    // Cross product of a to b and a to c to get the scalar that represents the signed area
    // We use it to normalize our barycentric coordinates (our weights)
    float denominator = vecAtoB.x * vecAtoC.y - vecAtoB.y * vecAtoC.x;

    // Don't want to divide by zero, now do we?
    // Check the absolute value against 1e-6f for floating precision errors
    if (std::abs(denominator) < 1e-6f) return { -1.0f, -1.0f, -1.0f };

    // Our weights tell us if the coordinates are within the triangle.
    // If the weights are negative, they're outside the triangle
    float weightB = (vecAtoPoint.x * vecAtoC.y - vecAtoPoint.y * vecAtoC.x) / denominator;
    float weightC = (vecAtoB.x * vecAtoPoint.y - vecAtoB.y * vecAtoPoint.x) / denominator;
    float weightA = 1.0f - weightB - weightC;

    // return our barycentric coords as a Vec3
    return { weightA, weightB, weightC };
}

// scale the red, green and blue channels, leaving alpha alone
static uint32_t shade(uint32_t color, float light) {
    uint32_t r = (uint32_t)(((color >> 16) & 0xFF) * light);
    uint32_t g = (uint32_t)(((color >> 8) & 0xFF) * light);
    uint32_t b = (uint32_t)((color & 0xFF) * light);
    return (color & 0xFF000000) | (r << 16) | (g << 8) | b;
}

// drawTriangle will draw a filled triangle using barycentric coordinates
// it will also take a depthBuffer to determine whether the triangle gets drawn in the first place
void drawTriangle(std::vector<uint32_t>& pixelBuffer, std::vector<float>& depthBuffer,
    Vertex vertexA, Vertex vertexB, Vertex vertexC,
    const Texture& texture) {
    // find our bound area
    int minX = (int)std::min({ vertexA.position.x, vertexB.position.x, vertexC.position.x });
    int maxX = (int)std::max({ vertexA.position.x, vertexB.position.x, vertexC.position.x });
    int minY = (int)std::min({ vertexA.position.y, vertexB.position.y, vertexC.position.y });
    int maxY = (int)std::max({ vertexA.position.y, vertexB.position.y, vertexC.position.y });

    // Clamp to the screen
    minX = std::max(minX, 0);
    maxX = std::min(maxX, SCREEN_WIDTH - 1);
    minY = std::max(minY, 0);
    maxY = std::min(maxY, SCREEN_HEIGHT - 1);

    // Test each pixel inside our bound area
    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            Vec3 weights = barycentricCoords({ vertexA.position.x, vertexA.position.y },
                { vertexB.position.x, vertexB.position.y },
                { vertexC.position.x, vertexC.position.y },
                { (float)x, (float)y });

            // if weights are all positive (which indicates a valid triangle)
            if (weights.x >= 0 && weights.y >= 0 && weights.z >= 0) {
                // get the z depth level by interpolation
                float interpolatedZ = weights.x * vertexA.position.z + weights.y * vertexB.position.z + weights.z * vertexC.position.z;

                // check the depth level against whatevers currently in the depth buffer
                // write to the pixel buffer if it's closer to the "camera"
                if (interpolatedZ < depthBuffer[y * SCREEN_WIDTH + x]) {
                    // interpolate UVs with weights for texture sampling
                    float invWA = 1.0f / vertexA.w;
                    float invWB = 1.0f / vertexB.w;
                    float invWC = 1.0f / vertexC.w;

                    float interpInvW = weights.x * invWA + weights.y * invWB + weights.z * invWC;

                    float u = (weights.x * vertexA.uv.x * invWA +
                        weights.y * vertexB.uv.x * invWB +
                        weights.z * vertexC.uv.x * invWC) / interpInvW;

                    float v = (weights.x * vertexA.uv.y * invWA +
                        weights.y * vertexB.uv.y * invWB +
                        weights.z * vertexC.uv.y * invWC) / interpInvW;

                    // get the color from the texture sample
                    float light = (weights.x * vertexA.light * invWA +
                        weights.y * vertexB.light * invWB +
                        weights.z * vertexC.light * invWC) / interpInvW;

                    uint32_t finalColor = shade(texture.sample(u, v), light);

                    setPixel(pixelBuffer, x, y, finalColor);
                    depthBuffer[y * SCREEN_WIDTH + x] = interpolatedZ;
                }
            }
        }
    }
}

// this handles initial math where we work with values that function between world coords and screen coords
Vec4 transformToClipSpace(const Vertex& vertex, const Mat4& mvp) {
    return Mat4::multiplyVec4(mvp, { vertex.position.x, vertex.position.y, vertex.position.z, 1.0f });
}

// a vertex in clip space, with everything that has to be clipped along with it
struct ClipVertex { Vec4 pos; Vec2 uv; float light; };

// this takes the clip space and transforms it to the screen
Vertex clipSpaceToScreen(const ClipVertex& v) {
    // Divide the perspective
    float inverseW = 1.0f / v.pos.w;

    // take the perspective and map it to screen coordinats
    float screenX = (v.pos.x * inverseW + 1.0f) * 0.5f * SCREEN_WIDTH;
    float screenY = (1.0f - v.pos.y * inverseW) * 0.5f * SCREEN_HEIGHT;
    float screenZ = v.pos.z * inverseW;
    return { { screenX, screenY, screenZ }, v.uv, v.pos.w, v.light };
}

// the point a fraction t of the way from a to b
static ClipVertex lerp(const ClipVertex& a, const ClipVertex& b, float t) {
    auto mix = [t](float x, float y) { return x + t * (y - x); };
    return {
        { mix(a.pos.x, b.pos.x), mix(a.pos.y, b.pos.y), mix(a.pos.z, b.pos.z), mix(a.pos.w, b.pos.w) },
        { mix(a.uv.x, b.uv.x), mix(a.uv.y, b.uv.y) },
        mix(a.light, b.light)
    };
}

void clipAndDrawTriangle(std::vector<uint32_t>& pixelBuffer, std::vector<float>& depthBuffer,
    const Vertex& vertexA, const Vertex& vertexB, const Vertex& vertexC,
    const Mat4& mvp, const Texture& texture) {
    const ClipVertex in[3] = {
        { transformToClipSpace(vertexA, mvp), vertexA.uv, vertexA.light },
        { transformToClipSpace(vertexB, mvp), vertexB.uv, vertexB.light },
        { transformToClipSpace(vertexC, mvp), vertexC.uv, vertexC.light }
    };
    const float nearPlane = 0.1f;

    // walk the three edges, keeping what's in front of the near plane
    ClipVertex out[4];
    int count = 0;
    for (int i = 0; i < 3; i++) {
        const ClipVertex& current = in[i];
        const ClipVertex& next = in[(i + 1) % 3];
        bool currentInside = current.pos.w > nearPlane;
        bool nextInside = next.pos.w > nearPlane;

        if (currentInside) out[count++] = current;
        if (currentInside != nextInside) {
            float t = (current.pos.w - nearPlane) / (current.pos.w - next.pos.w);
            out[count++] = lerp(current, next, t);
        }
    }

    // out now holds 0, 3 or 4 corners; draw them as a fan of triangles
    for (int i = 1; i + 1 < count; i++) {
        Vertex a = clipSpaceToScreen(out[0]);
        Vertex b = clipSpaceToScreen(out[i]);
        Vertex c = clipSpaceToScreen(out[i + 1]);
        if (!isBackFacing(a, b, c))
            drawTriangle(pixelBuffer, depthBuffer, a, b, c, texture);
    }
}

bool isBackFacing(const Vertex& a, const Vertex& b, const Vertex& c) {
    float edge1X = b.position.x - a.position.x;
    float edge1Y = b.position.y - a.position.y;
    float edge2X = c.position.x - a.position.x;
    float edge2Y = c.position.y - a.position.y;

    // z component of the cross product
    float crossZ = edge1X * edge2Y - edge1Y * edge2X;

    return crossZ >= 0;
}