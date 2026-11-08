#pragma once

#include "Utility/Json.h"
#include "Utility/SmartPointerUtils.h"

#include <vector>

namespace SnackerEngine
{
	/// Multiple variable handles can connect to one shared value (they are part of the same "group"). 
	/// If the value is changed through one of the handles, all handles in the group are notified.
	template <typename T>
	class VariableHandle
	{
	private:
		/// State of a handle. Groups only hold weak pointers to it.
		struct State
		{
			VariableHandle* owner;
			explicit State(VariableHandle* owner) : owner(owner) {}
		};
		/// A group of connected Handles sharing one value
		struct Group
		{
			T value;
			/// Members of the group, in the order they joined. Deleted entries are removed when 
			/// no notification is currently running
			std::vector<std::weak_ptr<State>> members;
			/// Number of currently running notifications (> 1 for nested set() calls). This is used to keep cleanup() from erasing
			/// entries and shrinking / reallocating the vector while a loop is iterating it by index.
			std::size_t notifyDepth = 0;
			explicit Group(const T& value) : value(value) {}
			/// Removes deleted or unsubscribed members if no notification is currently running.
			void cleanup()
			{
				if (notifyDepth > 0) return;
				std::erase_if(members, [](const std::weak_ptr<State>& member) { return member.expired(); });
			}
		};
		/// Note: group and state are either both set or both nullptr (invariant)
		/// Only the group pointer is truly shared between VariableHandles, state must be shared because it needs to be
		/// referenced by weak_ptr.
		std::shared_ptr<State> state;
		std::shared_ptr<Group> group;
		/// Set to true if the value was changed by another handle. Can be reset by calling reset().
		bool active = false;

		/// Helper function that creates a new group with the given value, containing only this handle
		void createNewGroup(const T& value) {
			std::shared_ptr<State> newState = std::make_shared<State>(this);
			std::shared_ptr<Group> newGroup = std::make_shared<Group>(value);
			newGroup->members.push_back(newState);
			state = std::move(newState);
			group = std::move(newGroup);
		}

		/// Helper function: Leaves the current group. Our entry in the group expires automatically.
		void leaveGroup() noexcept
		{
			if (state) {
				state->owner = nullptr;
				state.reset();
			}
			group.reset();
		}

		/// Helper function called to notify this handle of a value change.
		void notifyEvent() { active = true; onEvent(); }

		/// Helper function that notifies all members of the group except this handle.
		void notifyOthers();

		/// Static default value, necessary for .get() on handles that are not connected and have no value yet.
		static const T& defaultValue() { static const T value{}; return value; }

	protected:
		/// This function is called when the value was changed by another handle of the group.
		/// Note: Changing the value in here again may lead to infinite loops!
		virtual void onEvent() {}
	public:
		VariableHandle() = default;
		VariableHandle(const T& value) { createNewGroup(value); }
		/// Copied handles have the same value, but are not connected to any other handles.
		VariableHandle(const VariableHandle& other) { createNewGroup(other.get()); }
		/// Copy assignment sets the value (and thus notifies this handle's group)
		VariableHandle& operator=(const VariableHandle& other) { if (this != &other) set(other.get()); return *this; }
		/// Moved handles take over the group membership of the other handle
		VariableHandle(VariableHandle&& other) noexcept
			: state(std::move(other.state)), group(std::move(other.group)), active(other.active) {
			if (state) state->owner = this;
		}
		VariableHandle& operator=(VariableHandle&& other) noexcept;
		virtual ~VariableHandle() { leaveGroup(); }
		/// Connects this handle (and all handles it is connected to) with the group of the other handle.
		/// This handle and all connected handles take over the value of the other handle.
		void connect(VariableHandle& other);
		/// Leaves the current group. This handle keeps the current value.
		void disconnect();
		/// Returns true if this handle is connected to at least one other handle
		bool isConnected() const;
		/// Getters
		bool isActive() const { return active; }
		/// Resets the handle
		void reset() { active = false; }
		/// Returns the current value. Note: The reference is only valid until connect() or disconnect() is called on this handle.
		const T& get() const { return group ? group->value : defaultValue(); }
		/// Sets the value and notifies all other handles of the group
		void set(const T& value);
		/// Overloading of assignment operators and casts
		operator const T& () const { return get(); }
		VariableHandle& operator=(const T& value) { set(value); return *this; }
	};

	template<typename T>
	inline void VariableHandle<T>::notifyOthers()
	{
		if (!group) return;
		// Keep the group and own state alive, even if this handle is destroyed by a callback
		const std::shared_ptr<Group> keepAliveGroup = group;
		const std::shared_ptr<State> keepAliveState = state;
		// Handles joining during the notification are not notified. We access by index, since the vector
		// may grow and reallocate during callbacks.
		keepAliveGroup->notifyDepth += 1;
		const std::size_t count = keepAliveGroup->members.size();
		for (std::size_t i = 0; i < count; ++i) {
			std::shared_ptr<State> member = keepAliveGroup->members[i].lock();
			if (member && member != keepAliveState && member->owner) member->owner->notifyEvent();
		}
		keepAliveGroup->notifyDepth -= 1;
		keepAliveGroup->cleanup();
	}

	template<typename T>
	inline VariableHandle<T>& VariableHandle<T>::operator=(VariableHandle<T>&& other) noexcept
	{
		if (this != &other) {
			leaveGroup();
			state = std::move(other.state);
			group = std::move(other.group);
			if (state) state->owner = this;
			active = other.active;
		}
		return *this;
	}

	template<typename T>
	inline void VariableHandle<T>::connect(VariableHandle& other)
	{
		if (this == &other) return;
		if (!group) createNewGroup(T{});
		if (!other.group) other.createNewGroup(T{});
		if (group == other.group) return; // both handles are already in the group
		std::shared_ptr<Group> oldGroup = group; // Store old group, needed for cleanup at the end.
		const bool valueHasChanged = group->value != other.group->value;
		// Move all members of this group into the group of other. Store shared pointers to them s.t. we can notify a value change later.
		std::vector<std::shared_ptr<State>> movedMembers;
		for (std::weak_ptr<State>& weakMember : oldGroup->members) {
			std::shared_ptr<State> member = weakMember.lock();
			if (member && member->owner) {
				member->owner->group = other.group;
				other.group->members.push_back(member);
				movedMembers.push_back(member);
			}
			// Set the moved-from member to nullptr. It is erased during the next call to cleanup().
			weakMember.reset();
		}
		oldGroup->cleanup();
		// Notify the moved handles (and this handle) that they got a new value
		if (valueHasChanged) {
			for (const std::shared_ptr<State>& member : movedMembers) {
				if (member->owner) member->owner->notifyEvent();
			}
		}
	}

	template<typename T>
	inline void VariableHandle<T>::disconnect()
	{
		if (!isConnected()) return;
		std::shared_ptr<Group> oldGroup = group;
		std::shared_ptr<Group> newGroup = std::make_shared<Group>(oldGroup->value);
		// Remove ourselves from the old group
		for (std::weak_ptr<State>& member : oldGroup->members) {
			if (owner_equal(state, member)) {
				member.reset();
				break;
			}
		}
		newGroup->members.push_back(state);
		group = std::move(newGroup);
		oldGroup->cleanup();
	}

	template<typename T>
	inline bool VariableHandle<T>::isConnected() const
	{
		if (!group) return false;
		for (const std::weak_ptr<State>& weakMember : group->members) {
			std::shared_ptr<State> member = weakMember.lock();
			if (member && member != state && member->owner) return true;
		}
		return false;
	}

	template<typename T>
	inline void VariableHandle<T>::set(const T & value)
	{
		if (!group) createNewGroup(value);
		else {
			if (group->value != value) {
				group->value = value;
				notifyOthers();
			}
		}
	}

	template<typename T>
	bool isOfType(const nlohmann::json& json, JsonTag<VariableHandle<T>>)
	{
		return isOfType(json, JsonTag<T>{});
	}

	template<typename T>
	VariableHandle<T> parseJson(const nlohmann::json& json, JsonTag<VariableHandle<T>>)
	{
		return VariableHandle<T>(parseJson(json, JsonTag<T>{}));
	}

}