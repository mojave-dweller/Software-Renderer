#include <vector>
#include <algorithm>
#include "Rasterizer.h"
#include "Renderer.h"

// drawLine uses Bresenham's Line Algorithm
// Given two points, we figure out which pixels to draw a line between them
void drawLine(std::vector<uint32_t>& buffer, int x0, int y0, int x1, int y1, uint32_t color) {
    // total distance from x/y0 to x/y1
    int deltaX = abs(x1 - x0);
    int deltaY = abs(y1 - y0);
    // which way we're going
    int stepX = (x0 < x1) ? 1 : -1;
    int stepY = (y0 < y1) ? 1 : -1;
    // Error is used to determine later if we're moving horizontally, vertically, or both
    int error = deltaX - deltaY;

    while (x0 != x1 || y0 != y1) {
        // draw the first/next pixel
        setPixel(buffer, x0, y0, color);

        // determine the pixel movement and increment the steps
        int scaledError = 2 * error;
        if (scaledError > -deltaY) { error -= deltaY; x0 += stepX; }
        if (scaledError < deltaX) { error += deltaX; y0 += stepY; }
    }
    // draw the final pixel
    setPixel(buffer, x1, y1, color);
}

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

// drawTriangle will draw a filled triangle using barycentric coordinates
// it will also take a depthBuffer to determine whether the triangle gets drawn in the first place,
// and colors for each vertex to create Gouraud shading
void drawTriangle(std::vector<uint32_t>& pixelBuffer, std::vector<float>& depthBuffer,
    Vertex vertexA, Vertex vertexB, Vertex vertexC,
    Texture texture) {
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
                    uint32_t finalColor = texture.sample(u, v);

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

// this takes the clip space and transforms it to the screen
Vertex clipSpaceToScreen(const Vec4& clip, const Vec2& uv) {
    // Divide the perspective
    float inverseW = 1.0f / clip.w;

    // take the perspective and map it to screen coordinats
    float screenX = (clip.x * inverseW + 1.0f) * 0.5f * SCREEN_WIDTH;
    float screenY = (1.0f - clip.y * inverseW) * 0.5f * SCREEN_HEIGHT;
    float screenZ = clip.z * inverseW;
    return { { screenX, screenY, screenZ }, uv, clip.w };
}

void clipAndDrawTriangle(std::vector<uint32_t>& pixelBuffer, std::vector<float>& depthBuffer,
    const Vertex& vertexA, const Vertex& vertexB, const Vertex& vertexC,
    const Mat4& mvp, const Texture& texture) {
    // put our vertices into clip space
    Vec4 clipA = transformToClipSpace(vertexA, mvp);
    Vec4 clipB = transformToClipSpace(vertexB, mvp);
    Vec4 clipC = transformToClipSpace(vertexC, mvp);

    // establish our near plane and determine if our vertices are in front of the near place
    const float near = 0.1f;

    bool inA = clipA.w > near;
    bool inB = clipB.w > near;
    bool inC = clipC.w > near;

    // checks how many vertices are in front the near plane
    int insideCount = (int)inA + (int)inB + (int)inC;

    // if there are none, we're done! we don't need to do anything else
    if (insideCount == 0) return;

    // essentially calculate screen coordinates for all clip vertices
    if (insideCount == 3) {
        Vertex sA = clipSpaceToScreen(clipA, vertexA.uv);
        Vertex sB = clipSpaceToScreen(clipB, vertexB.uv);
        Vertex sC = clipSpaceToScreen(clipC, vertexC.uv);

        if (isBackFacing(sA, sB, sC)) return;

        drawTriangle(pixelBuffer, depthBuffer, sA, sB, sC, texture);
        return;
    }

    // helper lambda to find the intersection point of an edge with the near plane
    auto clipEdge = [&](const Vec4& inside, const Vec4& outside,
        const Vec2& uvIn, const Vec2& uvOut) -> std::pair<Vec4, Vec2> {
            float t = (inside.w - near) / (inside.w - outside.w);
            Vec4 clipped = {
                inside.x + t * (outside.x - inside.x),
                inside.y + t * (outside.y - inside.y),
                inside.z + t * (outside.z - inside.z),
                inside.w + t * (outside.w - inside.w)
            };
            Vec2 uvClipped = {
                uvIn.x + t * (uvOut.x - uvIn.x),
                uvIn.y + t * (uvOut.y - uvIn.y)
            };
            return { clipped, uvClipped };
        };

    // handle one vertex being in front of the near plane
    if (insideCount == 1) {
        const Vec4* in1; const Vec2* uvIn1;
        const Vec4* out1; const Vec2* uvOut1;
        const Vec4* out2; const Vec2* uvOut2;

        // essentially assign our in and out near plane vectors according to which 
        // vertex is in front of the near plane
        if (inA) { 
            in1 = &clipA; 
            uvIn1 = &vertexA.uv; 
            out1 = &clipB; 
            uvOut1 = &vertexB.uv; 
            out2 = &clipC; 
            uvOut2 = &vertexC.uv; 
        }
        else if (inB) { 
            in1 = &clipB; 
            uvIn1 = &vertexB.uv; 
            out1 = &clipA; 
            uvOut1 = &vertexA.uv; 
            out2 = &clipC; 
            uvOut2 = &vertexC.uv; 
        }
        else { 
            in1 = &clipC; 
            uvIn1 = &vertexC.uv; 
            out1 = &clipA; 
            uvOut1 = &vertexA.uv; 
            out2 = &clipB; 
            uvOut2 = &vertexB.uv; 
        }
        
        // assign vertices using our lerping lambda
        auto [clip1, uv1] = clipEdge(*in1, *out1, *uvIn1, *uvOut1);
        auto [clip2, uv2] = clipEdge(*in1, *out2, *uvIn1, *uvOut2);

        // finally draw it for this test case

        Vertex sIn1 = clipSpaceToScreen(*in1, *uvIn1);
        Vertex sClip1 = clipSpaceToScreen(clip1, uv1);
        Vertex sClip2 = clipSpaceToScreen(clip2, uv2);

        if (isBackFacing(sIn1, sClip1, sClip2)) return;

        drawTriangle(pixelBuffer, depthBuffer, sIn1, sClip1, sClip2, texture);
        return;
    }

    // same thing as inside count being 1, but inside count being 2 instead
    if (insideCount == 2) {
        const Vec4* in1; const Vec2* uvIn1;
        const Vec4* in2; const Vec2* uvIn2;
        const Vec4* out1; const Vec2* uvOut1;

        if (!inA) { 
            out1 = &clipA; 
            uvOut1 = &vertexA.uv; 
            in1 = &clipB; 
            uvIn1 = &vertexB.uv; 
            in2 = &clipC; 
            uvIn2 = &vertexC.uv; 
        }
        else if (!inB) { 
            out1 = &clipB; 
            uvOut1 = &vertexB.uv; 
            in1 = &clipA; 
            uvIn1 = &vertexA.uv; 
            in2 = &clipC; 
            uvIn2 = &vertexC.uv; 
        }
        else {
            out1 = &clipC; 
            uvOut1 = &vertexC.uv; 
            in1 = &clipA; 
            uvIn1 = &vertexA.uv; 
            in2 = &clipB; 
            uvIn2 = &vertexB.uv; 
        }

        auto [clip1, uv1] = clipEdge(*in1, *out1, *uvIn1, *uvOut1);
        auto [clip2, uv2] = clipEdge(*in2, *out1, *uvIn2, *uvOut1);

        Vertex sIn1 = clipSpaceToScreen(*in1, *uvIn1);
        Vertex sIn2 = clipSpaceToScreen(*in2, *uvIn2);
        Vertex sClip1 = clipSpaceToScreen(clip1, uv1);
        Vertex sClip2 = clipSpaceToScreen(clip2, uv2);

        if (!isBackFacing(sIn1, sIn2, sClip1))
            drawTriangle(pixelBuffer, depthBuffer, sIn1, sIn2, sClip1, texture);

        if (!isBackFacing(sIn2, sClip2, sClip1))
            drawTriangle(pixelBuffer, depthBuffer, sIn2, sClip2, sClip1, texture);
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