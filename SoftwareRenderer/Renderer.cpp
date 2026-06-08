#include <vector>
#include "Renderer.h"
#include "SRMath.h"

// setPixel will take a vector and call it our buffer. It will assign a color to a vector index
// and that vector index will be a coordinate for the window
void setPixel(std::vector<uint32_t>& buffer, int x, int y, uint32_t color) {
    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) return;
    buffer[y * SCREEN_WIDTH + x] = color;
}