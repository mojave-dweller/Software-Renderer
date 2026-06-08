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
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, 0);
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
    groundTexture.load("assets/soil.jpg");
    Camera camera;
    Mat4 projection = Mat4::perspective(FORTYFIVE_DEGREES, 0.1f, 100.0f);

    // Loop condition and event listener
    bool running = true;
    SDL_Event event;
    const uint8_t* keys = SDL_GetKeyboardState(nullptr);

    ModelImporter importer("assets/Mannequin.glb");
    std::vector<ModelVertex> modelVerts = importer.GetVertices();
    std::vector<unsigned int> modelIndices = importer.GetIndices();

    while (running) {
        // Handle closing the window via the windows x button or pressing escape
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) running = false;
        }
        if (keys[SDL_SCANCODE_W]) camera.moveForward(0.05f);
        if (keys[SDL_SCANCODE_S]) camera.moveForward(-0.05f);
        if (keys[SDL_SCANCODE_A]) camera.moveRight(-0.05f);
        if (keys[SDL_SCANCODE_D]) camera.moveRight(0.05f);
        if (keys[SDL_SCANCODE_Q]) camera.position.y += 0.05f;
        if (keys[SDL_SCANCODE_E]) camera.position.y -= 0.05f;
        if (keys[SDL_SCANCODE_LEFT])  camera.yaw -= 0.01f;
        if (keys[SDL_SCANCODE_RIGHT]) camera.yaw += 0.01f;
        if (keys[SDL_SCANCODE_UP])    camera.pitch += 0.01f;
        if (keys[SDL_SCANCODE_DOWN])  camera.pitch -= 0.01f;

        // Clear the buffers to avoid blending artifacts
        std::fill(depthBuffer.begin(), depthBuffer.end(), std::numeric_limits<float>::infinity());
        std::fill(pixelBuffer.begin(), pixelBuffer.end(), 0xFF000000);

        // Build the camera
        Mat4 model = Mat4::identity();
        Mat4 view = camera.getViewMatrix();
        Mat4 vp = Mat4::multiply(projection, view);
        Mat4 mvp = Mat4::multiply(vp, model);

        if (modelIndices.size() > 0) {
            for (int i = 0; i + 2 < modelIndices.size(); i += 3) {
                Vertex a = { modelVerts[modelIndices[i]].position,   modelVerts[modelIndices[i]].uv };
                Vertex b = { modelVerts[modelIndices[i + 1]].position, modelVerts[modelIndices[i + 1]].uv };
                Vertex c = { modelVerts[modelIndices[i + 2]].position, modelVerts[modelIndices[i + 2]].uv };

                clipAndDrawTriangle(pixelBuffer, depthBuffer, a, b, c, mvp, groundTexture);
            }
        }
        else{
            for (int i = 0; i + 2 < modelVerts.size(); i += 3) {
                Vertex a = { modelVerts[i].position, modelVerts[i].uv };
                Vertex b = { modelVerts[i + 1].position, modelVerts[i + 1].uv };
                Vertex c = { modelVerts[i + 2].position, modelVerts[i + 2].uv };

                clipAndDrawTriangle(pixelBuffer, depthBuffer, a, b, c, mvp, groundTexture);
            }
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