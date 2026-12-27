#pragma once

#include "Utility/Formatting.h"

#include <inttypes.h>

#ifdef DELETE
#undef DELETE
#endif

namespace SnackerEngine
{

	enum class RequestStatusCode : std::uint16_t
	{
		GET,
		PUT,
		POST,
		DELETE,
		CONNECT,
		DISCONNECT,
	};

	enum class ResponseStatusCode : std::uint16_t
	{
		OK = 200,
		BAD_REQUEST = 400,
		UNAUTHORIZED = 401,
		FORBIDDEN = 403,
		NOT_FOUND = 404,
		REQUEST_TIMEOUT = 408,
	};

	/// Checks if the given response status code is a successful response code
	bool isSuccessfulResponse(ResponseStatusCode code);
	/// Checks if the given response status code is a client or server error response code
	bool isErrorResponse(ResponseStatusCode code);

	template<> std::string to_string(const RequestStatusCode& requestStatusCode);
	template<> std::string to_string(const ResponseStatusCode& responseStatusCode);

}