#include <SDL.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <limits>

#include "SRMath.h"
#include "Texture.h"
#include "Rasterizer.h"
#include "Renderer.h"
#include "Camera.h"
#include "ModelImporter.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

int main(int argc, char* argv[])
{
    // Initialize SDL. Handle exceptions
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL init failed: " << SDL_GetError() << std::endl;
        return 1;
    }

    // Reference to the window. Title for window, window positions on desktop screen,
    // window sizes, and telling SDL to display the window
    SDL_Window* window = SDL_CreateWindow(
        "Software Renderer",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        800, 600,
        SDL_WINDOW_SHOWN
    );

    // Handle exception for window being a nullptr
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        return 1;
    }

    // Create the renderer and the frame buffer.
    // We'll use no special flags, and so therefore use the first video driver available (renderer)
    // We're gonna use the 32 bit color format update every frame upon loop, and every frame is the window
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, 0);
    SDL_Texture* frameBuffer = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        SCREEN_WIDTH, SCREEN_HEIGHT
    );

    // Vector created for storing pixel data
    std::vector<uint32_t> pixelBuffer(SCREEN_WIDTH * SCREEN_HEIGHT, 0xFF000000);
    std::vector<float> depthBuffer(SCREEN_WIDTH * SCREEN_HEIGHT, std::numeric_limits<float>::infinity());
    Texture groundTexture;
    if (!groundTexture.load("assets/soil.jpg")) {
        std::cerr << "Texture load failed: " << stbi_failure_reason() << std::endl;
        groundTexture.makeCheckerboard();
    }
    Camera camera;
    Mat4 projection = Mat4::perspective(FORTYFIVE_DEGREES, 0.1f, 100.0f);

    // Loop condition and event listener
    bool running = true;
    SDL_Event event;
    const uint8_t* keys = SDL_GetKeyboardState(nullptr);

    ModelImporter importer("assets/Mannequin.glb");
    std::vector<ModelVertex> modelVerts = importer.GetVertices();
    std::vector<unsigned int> modelIndices = importer.GetIndices();

    const bool useFallback = modelVerts.empty();
    float angle = 0.0f;

    if (useFallback) {
        std::cerr << "Model load failed, drawing fallback triangle" << std::endl;
        modelIndices.clear();
        modelVerts = {
            // position               normal       uv
            { { -0.5f, -0.5f, 0.0f },{ 0, 0, 1 },{ 0.0f, 1.0f } },
            { { 0.5f, -0.5f, 0.0f },{ 0, 0, 1 },{ 1.0f, 1.0f } },
            { { 0.0f,  0.5f, 0.0f },{ 0, 0, 1 },{ 0.5f, 0.0f } },

            { { 0.5f, -0.5f, 0.0f },{ 0, 0, -1 },{ 0.0f, 1.0f } },
            { { -0.5f, -0.5f, 0.0f },{ 0, 0, -1 },{ 1.0f, 1.0f } },
            { { 0.0f,  0.5f, 0.0f },{ 0, 0, -1 },{ 0.5f, 0.0f } },
        };
    }

    Uint64 lastTime = SDL_GetPerformanceCounter();
    const float moveSpeed = 2.0f;  // units per second
    const float turnSpeed = 1.0f;  // radians per second

    double totalMs = 0.0;
    int frameCount = 0;

    // direction from the surface toward the light (roughly unit length)
    const Vec3 toLight = { 0.40f, 0.60f, 0.69f };
    const float ambient = 0.25f;

    while (running) {
        // Handle closing the window via the windows x button or pressing escape
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) running = false;
        }

        Uint64 now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>(now - lastTime) / SDL_GetPerformanceFrequency();
        lastTime = now;
        dt = std::min(dt, 0.1f);  // avoid a huge jump after a stall

        if (keys[SDL_SCANCODE_W])    camera.moveForward(moveSpeed * dt);
        if (keys[SDL_SCANCODE_S])    camera.moveForward(-moveSpeed * dt);
        if (keys[SDL_SCANCODE_Q])    camera.position.y += moveSpeed * dt;
        if (keys[SDL_SCANCODE_A]) camera.moveRight(-moveSpeed * dt);
        if (keys[SDL_SCANCODE_D]) camera.moveRight(moveSpeed * dt);
        if (keys[SDL_SCANCODE_E]) camera.position.y -= moveSpeed * dt;
        if (keys[SDL_SCANCODE_LEFT])  camera.yaw -= turnSpeed * dt;
        if (keys[SDL_SCANCODE_RIGHT]) camera.yaw += turnSpeed * dt;
        if (keys[SDL_SCANCODE_UP])    camera.pitch += turnSpeed * dt;
        if (keys[SDL_SCANCODE_DOWN])  camera.pitch -= turnSpeed * dt;

        // Clear the buffers to avoid blending artifacts
        std::fill(depthBuffer.begin(), depthBuffer.end(), std::numeric_limits<float>::infinity());
        std::fill(pixelBuffer.begin(), pixelBuffer.end(), 0xFF000000);

        // Build the camera
        if (useFallback) angle += 1.0f * dt;  // 1 radian per second
        Mat4 model = useFallback ? Mat4::rotationY(angle) : Mat4::identity();
        Mat4 view = camera.getViewMatrix();
        Mat4 vp = Mat4::multiply(projection, view);
        Mat4 mvp = Mat4::multiply(vp, model);

        Uint64 drawStart = SDL_GetPerformanceCounter();

        // turn a loaded vertex into one the rasterizer can draw, lit
        auto litVertex = [&](const ModelVertex& v) {
            Vec4 n = Mat4::multiplyVec4(model, { v.normal.x, v.normal.y, v.normal.z, 0.0f });
            float length = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
            float diffuse = 0.0f;
            if (length > 0.0f)
                diffuse = std::max(0.0f, (n.x * toLight.x + n.y * toLight.y + n.z * toLight.z) / length);
            float light = ambient + (1.0f - ambient) * diffuse;
            return Vertex{ v.position, v.uv, 1.0f, light };
            };

        if (modelIndices.size() > 0) {
            for (int i = 0; i + 2 < modelIndices.size(); i += 3) {
                Vertex a = litVertex(modelVerts[modelIndices[i]]);
                Vertex b = litVertex(modelVerts[modelIndices[i + 1]]);
                Vertex c = litVertex(modelVerts[modelIndices[i + 2]]);

                clipAndDrawTriangle(pixelBuffer, depthBuffer, a, b, c, mvp, groundTexture);
            }
        }
        else {
            for (int i = 0; i + 2 < modelVerts.size(); i += 3) {
                Vertex a = litVertex(modelVerts[i]);
                Vertex b = litVertex(modelVerts[i + 1]);
                Vertex c = litVertex(modelVerts[i + 2]);

                clipAndDrawTriangle(pixelBuffer, depthBuffer, a, b, c, mvp, groundTexture);
            }
        }

        totalMs += (SDL_GetPerformanceCounter() - drawStart) * 1000.0 / SDL_GetPerformanceFrequency();
        if (++frameCount == 100) {
            char title[64];
            SDL_snprintf(title, sizeof(title), "Software Renderer - %.2f ms", totalMs / frameCount);
            SDL_SetWindowTitle(window, title);
            totalMs = 0.0;
            frameCount = 0;
        }

        //Vertex vertexA = { { -0.5f, -0.5f, 0.0f }, {0.0f, 1.0f } };
        //Vertex vertexB = { { 0.0f, 0.5f, 0.0f }, {0.5f, 0.0f } };
        //Vertex vertexC = { { 0.5f, -0.5f, 0.0f }, { 1.0f, 1.0f } };

        //clipAndDrawTriangle(pixelBuffer, depthBuffer, vertexA, vertexB, vertexC, mvp, groundTexture);

        // Update the frame, copy the frame to the renderer, present the renderer
        SDL_UpdateTexture(frameBuffer, nullptr, pixelBuffer.data(), SCREEN_WIDTH * sizeof(uint32_t));
        SDL_RenderCopy(renderer, frameBuffer, nullptr, nullptr);
        SDL_RenderPresent(renderer);
    }

    // Once we're done, handle our memory and pointers, and then close the window
    SDL_DestroyTexture(frameBuffer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}