#include "Network.h"

#include <stdexcept>

#ifdef _WINDOWS
#include <WinSock2.h>
#endif // _WINDOWS

namespace SnackerEngine
{

	void initializeNetwork()
	{
#ifdef _WINDOWS
		WSAData wsaData;
		WORD DllVersion = MAKEWORD(2, 1);
		if (WSAStartup(DllVersion, &wsaData) != 0) {
			throw std::runtime_error("Winsock Connection Failed!");
		}
#endif // _WINDOWS
	}

	void cleanupNetwork()
	{
#ifdef _WINDOWS
		WSACleanup();
#endif // _WINDOWS
	}

}
