# Software Renderer

A 3D software renderer built from scratch in C++ using SDL2. No graphics API — every pixel is computed on the CPU.

![Demo](demo.gif)
![Software Renderer Screenshot](screenshot.png)

## What This Demonstrates

- **Full rendering pipeline implemented from scratch** — vertex transformation, rasterization, depth testing, and texture sampling without OpenGL, DirectX, or Vulkan
- **Barycentric coordinate rasterization** with perspective-correct texture mapping
- **Z-buffer depth testing** for correct triangle occlusion
- **Near-plane clipping** to handle geometry straddling the camera
- **Back-face culling** for performance
- **First-person camera** with directional movement and look
- **3D model loading** — supports OBJ, GLTF, and GLB file formats

## Technical Details

The renderer implements the standard 3D pipeline manually:

1. Vertices are transformed through a model-view-projection matrix
2. Triangles straddling the near plane are clipped in clip space
3. Vertices are projected to screen space via perspective divide
4. Triangles are rasterized using barycentric coordinates
5. Each pixel is depth-tested against a z-buffer before writing
6. UV coordinates are interpolated with perspective correction and sampled from a texture

## Performance Note

The rasterizer originally passed the texture by value, copying the whole image once per triangle. Passing it by const reference removed that cost.
Frame generation currently sits at around 4ms.

## Building
1. Open SoftwareRenderer.slnx in Visual Studio
2. Restore NuGet packages (this installs SDL2)
3. Select Release and x64
4. Run from Visual Studio so the Assets folder is found

## Controls

| Key | Action |
|-----|--------|
| W/S | Move forward/backward |
| A/D | Strafe left/right |
| Q/E | Move up/down |
| Arrow keys | Look around |
| Escape | Quit |

## Building

Requires SDL2 (included via NuGet). Open the Visual Studio solution and build in Release mode for best performance.

## Known Limitations

- Performance scales with triangle screen coverage — large nearby meshes are slow
- Z-fighting visible on models with coplanar geometry
- No lighting — flat texture sampling only

## Libraries Used

- [SDL2](https://www.libsdl.org/) — window and pixel buffer presentation
- [stb_image](https://github.com/nothings/stb) — texture loading
- [nlohmann/json](https://github.com/nlohmann/json) — GLTF JSON parsing
