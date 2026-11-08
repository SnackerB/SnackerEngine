#pragma once

#include <memory>
#include <vector>

namespace SnackerEngine
{

	class EventHandle
	{
	private:
		/// State of a handle. Observables hold weak pointers to the state, and destroying the handle
		/// thus automatically ends all its subscriptions.
		struct State
		{
			EventHandle* owner;
			explicit State(EventHandle* owner) : owner(owner) {}
		};
		/// Shared pointer to this EventHandles state. Needs to be a shared pointer, s.t. the Observable can check
		/// if a given State is still owned by its EventHandle.
		std::shared_ptr<State> state;
		/// Set to true if an event occurred. Can be reset to false by calling reset().
		bool active = false;
		/// Returns the state.
		const std::shared_ptr<State>& getState();
		/// Called by observables when an event occurred
		void notifyEvent();
	protected:
		/// This function is called when an event happens. Should be overridden by derived handles.
		virtual void onEvent() {}
	public:
		/// Class representing an object that can be "observed" by handles
		class Observable
		{
		private:
			struct State
			{
				/// Vector of subscribed handles, in subscription order. Unsubscribed entries are removed
				/// when no trigger is currently running.
				std::vector<std::weak_ptr<EventHandle::State>> subscribers;
				/// Number of currently running trigger() calls (> 1 for nested triggers)
				std::size_t triggerDepth = 0;
				/// Removes unsubscribed entries if no trigger is currently running
				void cleanup();
			};
			/// State of an observable. We nest this as a shared_ptr to allow the destruction of an observable
			/// object during trigger() callbacks.
			std::shared_ptr<State> state;
		public:
			Observable() = default;
			/// Observables cannot be copied, but can be moved.
			Observable(const Observable& other) = delete;
			Observable& operator=(const Observable& other) = delete;
			Observable(Observable&& other) noexcept = default;
			Observable& operator=(Observable&& other) noexcept = default;
			~Observable() = default;
			/// Subscribes the given eventHandle to this observable
			void subscribe(EventHandle& eventHandle);
			/// Unsubscribes the given eventHandle from this observable
			void unsubscribe(EventHandle& eventHandle);
			/// Triggers an event and notifies all subscribed eventHandles. Callbacks may subscribe/unsubscribe/destroy
			/// handles and even destroy this observable!
			void trigger();
		};

		EventHandle() = default;
		/// Copied handles start unsubscribed and inactive
		EventHandle(const EventHandle&) {}
		EventHandle& operator=(const EventHandle& other);
		/// Moved handles take over all subscriptions of the other handle
		EventHandle(EventHandle&& other) noexcept;
		EventHandle& operator=(EventHandle&& other) noexcept;
		virtual ~EventHandle();
		/// Unsubscribes from all observables
		void unsubscribeFromAll();
		/// Getters
		bool isActive() const { return active; }
		/// Resets the handle
		void reset() { active = false; }
	};

}