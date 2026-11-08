#include "Utility/Animatable.h"

namespace SnackerEngine
{


	Animatable::Animatable(double duration, AnimationFunction::AnimationFunction animationFunction)
		: duration{ duration }, time{ 0.0 }, animationFunction{ std::move(animationFunction) } {}

	void Animatable::update(double dt)
	{
		time = std::max(0.0, std::min(time + dt, duration));
		onAnimate();
	}
	
	void Animatable::setDuration(double duration)
	{
		this->duration = duration;
		update(0.0);
	}

	void Animatable::setTime(double time)
	{
		this->time = time;
		update(0.0);
	}

	void Animatable::setAnimationFunction(AnimationFunction::AnimationFunction animationFunction)
	{
		this->animationFunction = std::move(animationFunction);
		update(0.0);
	}

}