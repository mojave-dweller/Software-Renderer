# Software Renderer

A 3D software renderer built from scratch in C++ using SDL2. No graphics API — every pixel is computed on the CPU.

![Demo](demo.gif)

## What This Demonstrates

- **Full rendering pipeline implemented from scratch** — vertex transformation, rasterization, depth testing, and texture sampling without OpenGL, DirectX, or Vulkan
- **Barycentric coordinate rasterization** with perspective-correct texture mapping
- **Gouraud shading** with per-vertex diffuse and ambient lighting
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
6. UV coordinates and vertex lighting are interpolated with perspective correction
7. The sampled texture color is scaled by the interpolated light

## Performance Note

The rasterizer originally passed the texture by value, copying the whole image once per triangle. Passing it by const reference removed that cost.
Draw time is typically 2-10 ms at 800x600 (Release x64).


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

## Known Limitations

- Performance scales with triangle screen coverage — large nearby meshes are slow
- Z-fighting visible on models with coplanar geometry
- A single fixed directional light, with no shadows or specular highlights

## Libraries Used

- [SDL2](https://www.libsdl.org/) — window and pixel buffer presentation
- [stb_image](https://github.com/nothings/stb) — texture loading
- [nlohmann/json](https://github.com/nlohmann/json) — GLTF JSON parsing
