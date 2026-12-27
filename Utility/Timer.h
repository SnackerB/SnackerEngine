#pragma once

#include <utility>
#include <string>
#include <concepts>
#include <limits>

namespace SnackerEngine
{
	class Timer
	{
		/// Time that should pass between two updates
		double timeStep;
		/// Time since last update
		double timeSinceLastUpdate;
		/// Maximum time that is caught up on after lagging behind
		double maxBacklog = std::numeric_limits<double>::infinity();
	public:
		/// Constructor using time step between updates. timeStep == 0.0 means the update function
		/// should be called as often as possible.
		explicit Timer(double timeStep = 0.0);
		/// Integers are forbidden, since they could be mistaken for frames per second. Use fromFramesPerSecond() instead.
		template<std::integral T> explicit Timer(T) = delete;
		/// Factory function implicitly computing the timeStep = 1.0 / framesPerSecond
		/// framesPerSecond == 0 means the update function should be called as often as possible
		static Timer fromFramesPerSecond(unsigned int framesPerSecond = 0);
		/// Resets the timer to zero
		void reset();
		/// Getters and setters
		double getTimeStep() const;
		double getFramesPerSecond() const;
		void setTimeStep(double timeStep);
		void setFramesPerSecond(unsigned int framesPerSecond);
		void setMaxBacklog(double maxBacklog);
		double getMaxBacklog() const { return maxBacklog; }
		/// Returns true if the update method should be called.
		/// The second return value is the time with which the update method should be called
		std::pair<bool, double> tick(double dt);
		/// Returns the time in seconds until tick() returns true again
		double getTimeUntilNextTick() const;
	};

	std::string getCurrentTimeAsString();
}