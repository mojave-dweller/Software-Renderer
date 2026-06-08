#pragma once
#include "SRMath.h"

struct Camera {
	Vec3 position;
	float yaw;
	float pitch;

	Camera() : position{ 0, 0, 3.0f }, yaw(0), pitch(0) {}

	Mat4 getViewMatrix() const {
		Mat4 rotateX = Mat4::rotationX(-pitch);
		Mat4 rotateY = Mat4::rotationY(-yaw);
		Mat4 trans = Mat4::translation(-position.x, -position.y, -position.z);

		return Mat4::multiply(rotateX, Mat4::multiply(rotateY, trans));
	}

	void moveForward(float speed) {
		position.x += sin(yaw) * speed;
		position.y += sin(pitch) * speed;
		position.z -= cos(yaw) * speed;
	}

	void moveRight(float speed) {
		position.x += cos(yaw) * speed;
		position.z += sin(yaw) * speed;
	}
};