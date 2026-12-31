#pragma once

#include "Math/Vec.h"
#include "Math/Mat.h"
#include "Math/Utility.h"

namespace SnackerEngine
{
	/// Class that represents a point of view in a 3D scene, can be used for easier rendering
	/// The coordinate system is right-handed, with z pointing up.
	class Camera
	{
	protected:
		/// Position of the camera
		Vec3f position{};
		/// Rotation around x-axis (= angle above the horizon) in [-pi/2, pi/2]
		float pitch{ 0.0f };
		/// Rotation around z-axis (= phi) in [0, 2pi)
		/// Initial value: Looking towards +y, +x is on the right
		float yaw{ degToRad(90.0f) };
		/// Field of view along y-axis of the camera
		float fovy{ degToRad(45.0f) };
		/// Aspect ratio of the screen. This is computed from Window in the constructor.
		float aspect{ 0.0f };
		/// Near clipping plane
		float nearPlane{ 0.1f };
		/// Far clipping plane
		float farPlane{ 100.0f };
	public:
		/// Constructor
		Camera();
		/// Virtual destructor
		virtual ~Camera() = default;
		/// Getters
		const Vec3f& getPosition() const { return position; }
		Vec3f getDirection() const;
		Vec3f getUp() const;
		Vec3f getRight() const;
		Mat4f getViewMatrix() const;
		Mat4f getProjectionMatrix() const;
		Mat4f getViewProjectionMatrix() const;
		float getPitch() const { return pitch; }
		float getYaw() const { return yaw; }
		float getFovy() const { return fovy; }
		float getAspect() const { return aspect; }
		float getNearPlane() const { return nearPlane; }
		float getFarPlane() const { return farPlane; }
		/// Setters
		virtual void setPosition(const Vec3f& position) { this->position = position; }
		void setDirection(const Vec3f& direction);
		void lookAt(const Vec3f& target) { setDirection(target - position); }
		void setPitch(float pitch); // Pitch is clamped to [-pi/2, pi/2]
		void setYaw(float yaw); // Yaw is wrapped to [0, 2pi)
		void setFovy(float fovy) { this->fovy = fovy; }
		void setAspect(float aspect) { this->aspect = aspect; }
		void setNearPlane(float nearPlane) { this->nearPlane = nearPlane; }
		void setFarPlane(float farPlane) { this->farPlane = farPlane; }
		/// Callback function for window resize
		void callbackWindowResize(const Vec2i& windowSize);
	};

	/// Simple first person camera that can be controlled via mouse and keyboard.
	class FPSCamera : public Camera
	{
	protected:
		/// global up vector
		Vec3f globalUp{ 0.0f, 0.0f, 1.0f };
		/// How fast the camera moves
		float speed{ 5.0f };
		/// How fast the camera is looking around
		float angleSpeed{ 0.0025f };
		/// How much the speed changes when using the scroll wheel
		float speedFactor{ 1.01f };
		/// Last mouse position
		Vec2d lastMousePosition{ 0.0f };
		/// If moving the mouse (i.e. looking around) is allowed
		bool isMouseMovement{ false };
		/// If moving the camera position via keyboard input is allowed
		bool isMovement{ false };
		/// Internal bools for updating the movement
		bool movingRight{ false };
		bool movingLeft{ false };
		bool movingUp{ false }; 
		bool movingDown{ false };
		bool movingForward{ false };
		bool movingBackward{ false };
	public:
		/// Getters
		const Vec3f& getGlobalUp() const { return globalUp; }
		float getSpeed() const { return speed; }
		float getAngleSpeed() const { return angleSpeed; }
		float getSpeedFactor() const { return speedFactor; }
		const Vec2d& getLastMousePosition() const { return lastMousePosition; }
		bool isEnableMouseMovement() const { return isMouseMovement; }
		bool isEnableMovement() const { return isMovement; }
		/// Setters
		void setSpeed(float speed) { this->speed = speed; }
		void setAngleSpeed(float angleSpeed) { this->angleSpeed = angleSpeed; }
		/// Update function after delta mouse movement of (dx, dy)
		void moveMouse(const Vec2d& delta);
		/// Update function, should be called regularly
		void update(double dt);
		/// Enabling and disabling different flags
		void setIsMouseMovement(bool isMouseMovement);
		void enableMouseMovement() { setIsMouseMovement(true); }
		void disableMouseMovement() { setIsMouseMovement(false); }
		void toggleMouseMovement() { setIsMouseMovement(!isMouseMovement); }
		void setIsMovement(bool isMovement);
		void enableMovement() { setIsMovement(true); }
		void disableMovement() { setIsMovement(false); }
		void toggleMovement() { setIsMovement(!isMovement); }
		/// Callback function for keyboard input
		void callbackKeyboard(const int& key, const int& scancode, const int& action, const int& mods);
		/// Callback function for mouse motion
		void callbackMouseMotion(const Vec2d& position);
		/// Callback function for mouse scrolling
		void callbackMouseScroll(const Vec2d& offset);
	};

	/// Camera that keeps looking at a target, even when the camera or the target moves
	class TargetCamera : public Camera
	{
		/// The point the camera looks at
		Vec3f target{};
	public:
		/// Getters
		const Vec3f& getTarget() const { return target; }
		/// Setters
		void setPosition(const Vec3f& position) override { Camera::setPosition(position); lookAt(target); }
		void setTarget(const Vec3f& target) { this->target = target; lookAt(target); }
	private:
		// Functions that would turn the camera away from the target are private
		using Camera::setDirection;
		using Camera::setPitch;
		using Camera::setYaw;
		using Camera::lookAt;
	};
}