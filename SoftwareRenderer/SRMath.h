#pragma once
#include <cmath>

// Screen sizes of course
const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;
const float SIXTY_DEGREES = 1.0472F;
const float FORTYFIVE_DEGREES = 0.7854f;
const float NINETY_DEGREES = 1.5708F;

struct Vec2 { float x, y; };

struct Vec3 { float x, y, z; };

struct Vec4 { float x, y, z, w; };

struct Vertex { Vec3 position; Vec2 uv; float w; float light; };

struct ModelVertex { Vec3 position; Vec3 normal; Vec2 uv; };

struct Mat4 {
	float m[4][4];

	// Setting up our camera perspective
	static Mat4 perspective(float fov, float near, float far) {
		float aspectRatio = (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT;
		float tanHalfFov = tan(fov / 2.0f);

		Mat4 result = {};
		// scale X based on field of view and screen shape
		result.m[0][0] = 1.0f / (aspectRatio * tanHalfFov);

		// scale y but with no aspect ratio as it's applied to x already
		result.m[1][1] = 1.0f / tanHalfFov;

		// remap z coordinates from near/far range into normalized ranges
		result.m[2][2] = -(far + near) / (far - near);
		result.m[2][3] = -(2.0f * far * near) / (far - near);

		// create actual depth
		result.m[3][2] = -1.0f;

		return result;
	}

	// identity function for easy grab
	static Mat4 identity() {
		Mat4 result = {};
		result.m[0][0] = 1.0f;
		result.m[1][1] = 1.0f;
		result.m[2][2] = 1.0f;
		result.m[3][3] = 1.0f;
		return result;
	}

	// simple multiply matrices by each other
	static Mat4 multiply(const Mat4& matrixA, const Mat4& matrixB) {
		Mat4 result = {};
		for (int row = 0; row < 4; row++) {
			for (int col = 0; col < 4; col++) {
				for (int k = 0; k < 4; k++)
				{
					result.m[row][col] += matrixA.m[row][k] * matrixB.m[k][col];
				} 
			}
		}

		return result;
	}

	// multiply a vector by a matrix to get a new vector
	static Vec4 multiplyVec4(const Mat4& mat, const Vec4& vec) {
		return {
			mat.m[0][0] * vec.x + mat.m[0][1] * vec.y + mat.m[0][2] * vec.z + mat.m[0][3] * vec.w,
			mat.m[1][0] * vec.x + mat.m[1][1] * vec.y + mat.m[1][2] * vec.z + mat.m[1][3] * vec.w,
			mat.m[2][0] * vec.x + mat.m[2][1] * vec.y + mat.m[2][2] * vec.z + mat.m[2][3] * vec.w,
			mat.m[3][0] * vec.x + mat.m[3][1] * vec.y + mat.m[3][2] * vec.z + mat.m[3][3] * vec.w,
		};
	}

	// The rest of the way down is all basic matrix math
	static Mat4 translation(float x, float y, float z) {
		Mat4 result = identity();
		result.m[0][3] = x;
		result.m[1][3] = y;
		result.m[2][3] = z;

		return result;
	}

	static Mat4 scaleBy(float x, float y, float z) {
		Mat4 result = identity();
		result.m[0][0] = x;
		result.m[1][1] = y;
		result.m[2][2] = z;

		return result;
	}

	static Mat4 rotationX(float angle) {
		Mat4 result = identity();
		result.m[1][1] = cos(angle);
		result.m[1][2] = -sin(angle);
		result.m[2][1] = sin(angle);
		result.m[2][2] = cos(angle);
		
		return result;
	}

	static Mat4 rotationY(float angle) {
		Mat4 result = identity();
		result.m[0][0] = cos(angle);
		result.m[0][2] = -sin(angle);
		result.m[2][0] = sin(angle);
		result.m[2][2] = cos(angle);

		return result;
	}

	static Mat4 rotationZ(float angle) {
		Mat4 result = identity();
		result.m[0][0] = cos(angle);
		result.m[0][1] = -sin(angle);
		result.m[1][0] = sin(angle);
		result.m[1][1] = cos(angle);

		return result;
	}
};