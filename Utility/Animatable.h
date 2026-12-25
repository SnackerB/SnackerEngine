#pragma once

#include "Utility/AnimationFunctions.h"
#include "Utility/Handles/VariableHandle.h"
#include "Utility/Interpolation.h"

#include <algorithm>

namespace SnackerEngine
{

	class Animatable
	{
	protected:
		double duration;
		double time;
		AnimationFunction::AnimationFunction animationFunction;
		/// This function is called whenever the current value changes. Can be overridden
		virtual void onAnimate() {}
	public:
		Animatable(double duration, AnimationFunction::AnimationFunction animationFunction = AnimationFunction::linear);
		Animatable(const Animatable&) = default;
		Animatable& operator=(const Animatable&) = default;
		Animatable(Animatable&&) noexcept = default;
		Animatable& operator=(Animatable&&) noexcept = default;
		virtual ~Animatable() = default;
		/// Updates the animation with timestep dt. Can be overridden for custom animation procedure.
		virtual void update(double dt);
		/// Returns true when the animation has finished
		bool isFinished() const { return time >= duration; }
		/// Getters
		double getDuration() const { return duration; }
		double getTime() const { return time; }
		const AnimationFunction::AnimationFunction& getAnimationFunction() const { return animationFunction; }
		/// Setters
		void setDuration(double duration);
		void setTime(double time);
		void setAnimationFunction(AnimationFunction::AnimationFunction animationFunction);
	};

	template<typename T>
	class ValueAnimatable : public Animatable
	{
	private:
		T startVal;
		T stopVal;
		VariableHandle<T> variableHandle;
	protected:
		/// This function is called whenever the current value changes. Can be overridden
		virtual void onValueAnimate(const T& currentVal);
	public:
		ValueAnimatable(const T& startVal, const T& stopVal, double duration, AnimationFunction::AnimationFunction animationFunction = AnimationFunction::linear);
		/// Updates the animation with timestep dt. Can be overridden for custom animation procedure.
		virtual void update(double dt) override;
		/// Getters
		const T& getStartVal() const { return startVal; }
		const T& getStopVal() const { return stopVal; }
		VariableHandle<T>& getVariableHandle() { return variableHandle; }
		/// Setters
		void setStartVal(const T& startVal);
		void setStopVal(const T& stopVal);
	};

	template<typename T>
	inline void ValueAnimatable<T>::onValueAnimate(const T& currentVal)
	{
		variableHandle = currentVal;
	}

	template<typename T>
	inline ValueAnimatable<T>::ValueAnimatable(const T& startVal, const T& stopVal, double duration, AnimationFunction::AnimationFunction animationFunction)
		: Animatable(duration, std::move(animationFunction)), startVal{ startVal }, stopVal{ stopVal }, variableHandle{ startVal } {}

	template<typename T>
	inline void ValueAnimatable<T>::update(double dt)
	{
		time = std::max(0.0, std::min(time + dt, duration));
		double percentage = 1.0;
		if (duration > 0.0) percentage = time / duration;
		percentage = animationFunction(percentage);
		onAnimate();
		onValueAnimate(interpolate(startVal, stopVal, percentage));
	}

	template<typename T>
	inline void ValueAnimatable<T>::setStartVal(const T& startVal)
	{
		this->startVal = startVal;
		update(0.0);
	}

	template<typename T>
	inline void ValueAnimatable<T>::setStopVal(const T& stopVal)
	{
		this->stopVal = stopVal;
		update(0.0);
	}


}