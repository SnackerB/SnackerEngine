#pragma once

#include <memory>

namespace SnackerEngine
{

	/// Returns true if both pointers share the same owner.
	/// (this function is implemented in the C++26 standard, which is not yet available in Microsoft VS).
	template<typename T, typename U>
	bool owner_equal(const std::shared_ptr<T>& sharedPtr, const std::weak_ptr<U>& weakPtr) noexcept {
		return !sharedPtr.owner_before(weakPtr) && !weakPtr.owner_before(sharedPtr);
	}

}