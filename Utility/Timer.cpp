#include "Utility/Timer.h"
#include "Utility/Assertions.h"

#include <chrono>
#include <exception>
#include <format>
#include <algorithm>

namespace SnackerEngine
{
	Timer::Timer(double timeStep)
		: timeStep(timeStep), timeSinceLastUpdate(0.0) 
	{
		ASSERT(timeStep >= 0.0);
	}

	Timer Timer::fromFramesPerSecond(unsigned int framesPerSecond)
	{
		return Timer(framesPerSecond == 0 ? 0.0 : 1.0 / static_cast<double>(framesPerSecond));
	}

	void Timer::reset()
	{
		timeSinceLastUpdate = 0.0;
	}

	double Timer::getTimeStep() const
	{
		return timeStep;
	}

	double Timer::getFramesPerSecond() const
	{
		return timeStep == 0.0 ? 0.0 : 1.0 / timeStep;
	}

	void Timer::setTimeStep(double timeStep)
	{
		ASSERT(timeStep >= 0.0);
		this->timeStep = timeStep;
	}

	void Timer::setFramesPerSecond(unsigned int framesPerSecond)
	{
		this->timeStep = framesPerSecond == 0 ? 0.0 : 1.0 / static_cast<double>(framesPerSecond);
	}

	void Timer::setMaxBacklog(double maxBacklog)
	{
		ASSERT(maxBacklog >= 0);
		this->maxBacklog = maxBacklog;
	}

	std::pair<bool, double> Timer::tick(double dt)
	{
		if (timeStep == 0.0) {
			return { true, dt };
		}
		timeSinceLastUpdate += dt;
		if (timeSinceLastUpdate >= timeStep) {
			// If we're lagging behind we're running updates as fast as possible until we caught up. 
			timeSinceLastUpdate = std::min(timeSinceLastUpdate - timeStep, maxBacklog);
			return { true, timeStep };
		}
		return { false, 0.0 };
	}

	double Timer::getTimeUntilNextTick() const
	{
		return std::max(0.0, timeStep - timeSinceLastUpdate);
	}

	std::string getCurrentTimeAsString()
	{
		const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
		try {
			const std::chrono::zoned_time localTime{ std::chrono::current_zone(), now };
			return std::format("{:%F %T}", localTime);
		}
		catch (const std::exception&) {
			// Time zone data is unavailable, e.g. missing tzdata on Linux. Fall back to UTC.
		}
		return std::format("{:%F %T} UTC", now);
	}
}
