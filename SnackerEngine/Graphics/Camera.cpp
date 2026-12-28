#include "Graphics/Camera.h"
#include "Math/Utility.h"
#include "Graphics/Renderer.h"
#include "Core/Engine.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace SnackerEngine
{
	
	static float computeAspect(Vec2i dimensions)
	{
		return static_cast<float>(dimensions.x) / static_cast<float>(dimensions.y);
	}

	Camera::Camera()
	{
		aspect = computeAspect(Renderer::getScreenDimensions());
	}

	Vec3f Camera::getDirection() const
	{
		float cosPitch = std::cos(pitch);
		return { -std::sin(yaw) * cosPitch, std::sin(pitch), -cosPitch * std::cos(yaw) };
	}

	Vec3f Camera::getUp() const
	{
		float sinPitch = std::sin(pitch);
		return { std::sin(yaw) * sinPitch, std::cos(pitch), std::cos(yaw) * sinPitch};
	}

	Vec3f Camera::getRight() const
	{
		return { std::cos(yaw), 0.0f, -std::sin(yaw) };
	}

	Mat4f Camera::getViewMatrix() const
	{
		return Mat4f::ViewPositionDirection(position, getDirection(), getUp());
	}

	Mat4f Camera::getProjectionMatrix() const
	{
		return Mat4f::PerspectiveProjection(fovy, aspect, nearPlane, farPlane);
	}

	Mat4f Camera::getViewProjectionMatrix() const
	{
		return getProjectionMatrix() * getViewMatrix();
	}

	void Camera::setDirection(const Vec3f& direction)
	{
		// Inverse of getDirection(). The direction doesn't have to be normalized
		setPitch(std::asin(direction.y / direction.magnitude()));
		setYaw(std::atan2(-direction.x, -direction.z));
	}

	void Camera::setPitch(float pitch)
	{
		constexpr float halfPi = std::numbers::pi_v<float> / 2.0f;
		this->pitch = std::clamp(pitch, -halfPi, halfPi);
	}

	void Camera::setYaw(float yaw)
	{
		constexpr float twoPi = 2.0f * std::numbers::pi_v<float>;
		this->yaw = std::fmod(yaw, twoPi);
		// fmod keeps the sign
		if (this->yaw < 0.0f) this->yaw += twoPi;
	}

	void Camera::callbackWindowResize(const Vec2i& dimensions)
	{
		setAspect(computeAspect(dimensions));
	}

	void FPSCamera::moveMouse(const Vec2d& delta)
	{
		setYaw(yaw - angleSpeed * static_cast<float>(delta.x));
		setPitch(pitch - angleSpeed * static_cast<float>(delta.y));
	}

	void FPSCamera::update(double dt)
	{
		Vec3f velocity(0.0f);
		Vec3f direction = getDirection();
		Vec3f right = getRight();
		if (movingForward) velocity += direction;
		else if (movingBackward) velocity -= direction;
		if (movingLeft) velocity -= right;
		else if (movingRight) velocity += right;
		if (movingUp) velocity += globalUp;
		else if (movingDown) velocity -= globalUp;
		velocity.normalize();
		velocity *= speed;
		position += velocity * static_cast<float>(dt);
	}

	void FPSCamera::setIsMouseMovement(bool isMouseMovement)
	{
		if (isMouseMovement == this->isMouseMovement) return;
		if (isMouseMovement) {
			// Enable mouse movement
			Renderer::hideCursor();
			lastMousePosition = Engine::getMousePosition();
		}
		else {
			// Disable mouse movement
			Renderer::unhideCursor();
		}
		this->isMouseMovement = isMouseMovement;
	}

	void FPSCamera::setIsMovement(bool isMovement)
	{
		if (isMovement == this->isMovement) return;
		if (!isMovement) {
			// Disable movement
			movingBackward = false;
			movingDown = false;
			movingForward = false;
			movingLeft = false;
			movingRight = false;
			movingUp = false;
		}
		this->isMovement = isMovement;
	}

	void FPSCamera::callbackKeyboard(const int& key, const int& scancode, const int& action, const int& mods)
	{
		if (!isMovement) return;
		if (action == GLFW_PRESS)
		{
			switch (key)
			{
			case GLFW_KEY_W: movingForward = true; movingBackward = false; break;
			case GLFW_KEY_S: movingBackward = true; movingForward = false; break;
			case GLFW_KEY_A: movingLeft = true; movingRight = false; break;
			case GLFW_KEY_D: movingRight = true; movingLeft = false; break;
			case GLFW_KEY_E: movingUp = true; movingDown = false; break;
			case GLFW_KEY_Q: movingDown = true;  movingUp = false; break;
			default: break;
			}
		}
		else if (action == GLFW_RELEASE)
		{
			switch (key)
			{
			case GLFW_KEY_W: movingForward = false; break;
			case GLFW_KEY_S: movingBackward = false; break;
			case GLFW_KEY_A: movingLeft = false; break;
			case GLFW_KEY_D: movingRight = false; break;
			case GLFW_KEY_E: movingUp = false; break;
			case GLFW_KEY_Q: movingDown = false; break;
			default: break;
			}
		}
	}

	void FPSCamera::callbackMouseMotion(const Vec2d& position)
	{
		if (isMouseMovement)
		{
			moveMouse(position - lastMousePosition);
			lastMousePosition = position;
		}
	}

	void FPSCamera::callbackMouseScroll(const Vec2d& offset)
	{
		if (isMouseMovement) speed *= std::pow(speedFactor, static_cast<float>(offset.y));
	}

}