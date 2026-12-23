#pragma once
#include <vector>
#include <string>
#include <algorithm>
#include "stb_image.h"

struct Texture {
	// our pixel map in a vector, similar to our pixelBuffer in main
	std::vector<uint32_t> pixels;
	// sizes of texture of course
	int width;
	int height;

	// load the file, assign pixels in the vector from the file
	bool load(const std::string& filePath) {
		// channels is the output of how many channels we get in an image
		// however, we are always forcing 4
		int channels;
		uint8_t *data = stbi_load(filePath.c_str(), &width, &height, &channels, 4);

		// no image if file is null
		if (!data) return false;

		pixels.resize(width * height);
		for (int i = 0; i < width * height; i++) {
			// grab RGBA channels individually
			uint8_t red = data[i * 4 + 0];
			uint8_t green = data[i * 4 + 1];
			uint8_t blue = data[i * 4 + 2];
			uint8_t alpha = data[i * 4 + 3];

			// assign the channels to a final color in our pixels vector
			pixels[i] = (alpha << 24) | (red << 16) | (green << 8) | blue;
		}
		stbi_image_free(data);
		return true;
	}

	uint32_t sample(float u, float v) const {
		// clamp our horizontal and vertical coordinates of image between 0.0f and 1.0f
		u = std::max(0.0f, std::min(1.0f, u));
		v = std::max(0.0f, std::min(1.0f, v));

		// convert picture coordinates to pixel coordinates
		int x = (int)(u * (width - 1));
		int y = (int)(v * (height - 1));

		return pixels[y * width + x];
	}

	void makeCheckerboard(int size = 64, int square = 8) {
		width = height = size;
		pixels.resize(size * size);
		for (int y = 0; y < size; y++)
			for (int x = 0; x < size; x++)
				pixels[y * size + x] =
				((x / square + y / square) % 2) ? 0xFFFFFFFF : 0x20202020;
	}
};