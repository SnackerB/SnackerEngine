#include "Utility/Handles/EventHandle.h"
#include "Utility/SmartPointerUtils.h"

namespace SnackerEngine
{

	/// ===============================================================================================================
	/// EventHandle
	/// ===============================================================================================================
	
#pragma region EventHandle
	const std::shared_ptr<EventHandle::State>& EventHandle::getState()
	{
		// Note: We lazily construct the state only when it is required, this way we don't have to put extra logic
		// into the constructors!
		if (!state) state = std::make_shared<State>(this);
		return state;
	}

	void EventHandle::notifyEvent()
	{
		active = true;
		onEvent();
	}

	EventHandle& EventHandle::operator=(const EventHandle& other)
	{
		if (this != &other) {
			unsubscribeFromAll();
			active = false;
		}
		return *this;
	}

	EventHandle::EventHandle(EventHandle&& other) noexcept
		: state(std::move(other.state)), active(other.active)
	{
		if (state) state->owner = this;
	}

	EventHandle& EventHandle::operator=(EventHandle&& other) noexcept
	{
		if (this != &other) {
			unsubscribeFromAll();
			state = std::move(other.state);
			if (state) state->owner = this;
			active = other.active;
		}
		return *this;
	}

	EventHandle::~EventHandle()
	{
		unsubscribeFromAll();
	}

	void EventHandle::unsubscribeFromAll()
	{
		if (state) {
			// Note: we set the owner to nullptr in case a running trigger still holds the state
			state->owner = nullptr;
			// state.reset makes all weak_ptrs in observables expire automatically
			state.reset();
		}
	}
#pragma endregion

	/// ===============================================================================================================
	/// Observable
	/// ===============================================================================================================

#pragma region Observable
	void EventHandle::Observable::State::cleanup()
	{
		if (triggerDepth > 0) return;
		// This checks if the EventHandle pointing to the state still exists. If it doesn't, we can delete the weak_ptr.
		std::erase_if(subscribers, [](const std::weak_ptr<EventHandle::State>& subscriber) { return subscriber.expired(); });
	}

	void EventHandle::Observable::subscribe(EventHandle& eventHandle)
	{
		// Note: We lazily construct the state only when it is required, this way we don't have to put extra logic
		// into the constructors!
		if (!state) state = std::make_shared<State>();
		state->cleanup();
		const auto& handleState = eventHandle.getState();
		bool alreadySubscribed = false;
		for (const std::weak_ptr<EventHandle::State>& subscriber : state->subscribers) {
			if (owner_equal(handleState, subscriber)) {
				alreadySubscribed = true;
				break;
			}
		}
		// handleState is automatically converted to weak_ptr
		if (!alreadySubscribed) state->subscribers.push_back(handleState);
	}

	void EventHandle::Observable::unsubscribe(EventHandle & eventHandle)
	{
		if (!state || !eventHandle.state) return;
		for (std::weak_ptr<EventHandle::State>& subscriber : state->subscribers) {
			if (owner_equal(eventHandle.state, subscriber)) {
				// Note: Could be called inside trigger(), so we don't erase from the vector but reset the weak_ptr.
				// subscribers are later removed from the vector when cleanup() is called.
				subscriber.reset();
				break;
			}
		}
		state->cleanup();
	}

	void EventHandle::Observable::trigger()
	{
		if (!state) return;
		// Keep the state alive, even if this observable is destroyed by a callback!
		const std::shared_ptr<State> keepAlive = state;
		keepAlive->triggerDepth += 1;
		// Handles subscribed during this trigger are only notified from the next trigger onwards.
		const std::size_t count = keepAlive->subscribers.size();
		// We access by index, since the vector may grow and reallocate during callbacks.
		for (std::size_t i = 0; i < count; ++i) {
			// Make shared ptr from weak ptr (can be nullptr)
			std::shared_ptr<EventHandle::State> subscriber = keepAlive->subscribers[i].lock();
			if (subscriber && subscriber->owner) {
				subscriber->owner->notifyEvent();
			}
		}
		keepAlive->triggerDepth -= 1;
		keepAlive->cleanup();
	}
#pragma endregion

}