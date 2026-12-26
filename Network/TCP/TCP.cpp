#include "TCP.h"

#ifdef _WINDOWS
#include <WinSock2.h>
#include <WS2tcpip.h>
#endif // _WINDOWS
#ifdef _LINUX
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <cerrno>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <poll.h>
#endif // _LINUX
#include <iostream>
#include <cstring>

namespace SnackerEngine
{

	/// The IP address of the SERP server
	static std::string SERPServerAddress = "45.131.109.173"; // "127.0.0.1"

	bool setSERPServerIPAddress(std::string_view address)
	{
		std::string newAddress(address);
		in_addr parsedAddress{};
		if (inet_pton(AF_INET, newAddress.c_str(), &parsedAddress) != 1) return false;
		SERPServerAddress = std::move(newAddress);
		return true;
	}

	int getSERPServerPort()
	{
		return 7777;
	}

	int getSERPServerDataPort()
	{
		return 7778;
	}

	sockaddr_in getSERPServerAddressTCP()
	{
		sockaddr_in result{};
		result.sin_family = AF_INET;
		inet_pton(AF_INET, SERPServerAddress.c_str(), &result.sin_addr.s_addr);
		result.sin_port = htons(getSERPServerPort());
		return result;
	}

	bool compare(const sockaddr_in& addr1, const sockaddr_in& addr2)
	{
		return
			addr1.sin_family == addr2.sin_family &&
			addr1.sin_addr.s_addr == addr2.sin_addr.s_addr &&
			addr1.sin_port == addr2.sin_port;
	}

	std::string addressToString(const sockaddr_in& addr)
	{
		char ipStr[INET_ADDRSTRLEN] = {};
		if (inet_ntop(AF_INET, &addr.sin_addr, ipStr, sizeof(ipStr)) == nullptr) {
			return "<unknown address>";
		}
		return std::string(ipStr) + ":" + std::to_string(ntohs(addr.sin_port));
	}

	std::optional<SocketTCP> createSocketTCP(int port)
	{
		SocketTCP result{};
		// Create socket
#ifdef _WINDOWS
		result.sock = socket(AF_INET, SOCK_STREAM, NULL);
#endif // _WINDOWS
#ifdef _LINUX
		result.sock = socket(AF_INET, SOCK_STREAM, 0);
#endif // _LINUX
		if (result.sock == -1) return std::nullopt;
		result.valid = true;
		// bind socket to port
		result.addr.sin_family = AF_INET;
		result.addr.sin_port = htons(port);
		result.addr.sin_addr.s_addr = INADDR_ANY;
		if (bind(result.sock, (sockaddr*)&result.addr, sizeof(result.addr)) != 0) return std::nullopt;
		return std::move(result);
	}

	bool setToNonBlocking(SocketTCP& socket)
	{
#ifdef _WINDOWS
		u_long mode = 1;  // 1 to enable non-blocking socket
		return ioctlsocket(socket.sock, FIONBIO, &mode) == 0;
#endif // _WINDOWS
#ifdef _LINUX
		int flags = fcntl(socket.sock, F_GETFL, 0);
    	if (flags == -1) return false;
    	flags |= O_NONBLOCK;
    	return (fcntl(socket.sock, F_SETFL, flags) != -1);
#endif // _LINUX
	}

	bool markAsListen(SocketTCP& socket, int backlog_queue_size)
	{
		return listen(socket.sock, backlog_queue_size) == 0;
	}

	bool connectTo(SocketTCP& socket, const sockaddr_in& addr)
	{
		int result = connect(socket.sock, (const sockaddr*)&addr, sizeof(sockaddr_in));
		if (result == 0) {
			return true;
		}
		return false;
	}

	ConnectResult connectToNonBlocking(SocketTCP& socket, const sockaddr_in& addr)
	{
		// Check if a previous connection attempt has failed in the meantime
		int previousError = 0;
		socklen_t length = sizeof(previousError);
		if (getsockopt(socket.sock, SOL_SOCKET, SO_ERROR, (char*)&previousError, &length) == 0 && previousError != 0) {
			return ConnectResult{ ConnectResult::Result::ERROR, previousError };
		}
		// Connect
		int result = connect(socket.sock, (const sockaddr*)&addr, sizeof(sockaddr_in));
		if (result == 0) {
			return ConnectResult{ ConnectResult::Result::SUCCESS, 0 };
		}
		else {
#ifdef _WINDOWS
			int error = WSAGetLastError();
			if (error == WSAEINPROGRESS || error == WSAEWOULDBLOCK || error == WSAEALREADY) {
				return ConnectResult{ ConnectResult::Result::PENDING, 0 };
			}
			else if (error == WSAEISCONN) {
				return ConnectResult{ ConnectResult::Result::SUCCESS, 0 };
			}
			else {
				return ConnectResult{ ConnectResult::Result::ERROR, error };
			}
#endif // _WINDOWS
#ifdef _LINUX
			int error = errno;
			if (error == EINPROGRESS || error == EWOULDBLOCK || error == EALREADY) {
				return ConnectResult{ ConnectResult::Result::PENDING, 0 };
			}
			else if (error == EISCONN) {
				return ConnectResult{ ConnectResult::Result::SUCCESS, 0 };
			}
			else {
				return ConnectResult{ ConnectResult::Result::ERROR, error };
			}
#endif // _LINUX
		}
	}

#ifdef _LINUX
	// Sending over a closed connection should give an error instead of ending the program
	// (otherwise os will send SIGPIPE, which we don't catch, and the program will terminate).
	static constexpr int sendFlags = MSG_NOSIGNAL;
#else
	static constexpr int sendFlags = 0;
#endif

	bool sendTo(const SocketTCP& socket, ConstantBufferView buffer)
	{
		return send(socket.sock, (const char*) buffer.getDataPtr(), static_cast<int>(buffer.size()), sendFlags) >= 0;
	}

	std::optional<std::size_t> sendToNonBlocking(const SocketTCP& socket, ConstantBufferView buffer)
	{
		int result = send(socket.sock, (const char*)buffer.getDataPtr(), static_cast<int>(buffer.size()), sendFlags);
		if (result >= 0) return std::size_t(result);
#ifdef _WINDOWS
		int error = WSAGetLastError();
		if (error == WSAEWOULDBLOCK) {
			return 0;
		}
#endif // _WINDOWS
#ifdef _LINUX
		int error = errno;
		if (error == EWOULDBLOCK) {
			return 0;
		}
#endif // _LINUX
		else {
			std::cout << "send() failed with error code " << error << std::endl;
			return std::nullopt;
		}
	}

	ReceiveFromResult receiveFrom(const SocketTCP& socket, BufferView storageBuffer)
	{
		std::vector<std::byte> data{};
#ifdef _WINDOWS
		int result = recv(socket.sock, (char*)storageBuffer.getDataPtr(), static_cast<int>(storageBuffer.size()), NULL);
#endif // _WINDOWS
#ifdef _LINUX
		int result = recv(socket.sock, (char*)storageBuffer.getDataPtr(), static_cast<int>(storageBuffer.size()), 0);
#endif // _LINUX
		if (result > 0) {
			data.resize(data.size() + result);
			memcpy(&(data[0]), storageBuffer.getDataPtr(), result);
			return ReceiveFromResult{ Buffer(std::move(data)), std::nullopt };
		}
		else if (result == 0) {
			// disconnect
			return ReceiveFromResult{ std::nullopt, 0 };
		}
		else {
#ifdef _WINDOWS
			int error = WSAGetLastError();
#endif // _WINDOWS
#ifdef _LINUX
			int error = errno;
#endif // _LINUX
			std::cout << "recv() failed with error code " << error << std::endl;
			return ReceiveFromResult{ std::nullopt, error };
		}
	}

	ReceiveFromResult receiveFromNonBlocking(const SocketTCP& socket, BufferView storageBuffer)
	{
		std::vector<std::byte> data{};
#ifdef _WINDOWS
		int result = recv(socket.sock, (char*)storageBuffer.getDataPtr(), static_cast<int>(storageBuffer.size()), NULL);
#endif // _WINDOWS
#ifdef _LINUX
		int result = recv(socket.sock, (char*)storageBuffer.getDataPtr(), static_cast<int>(storageBuffer.size()), 0);
#endif // _LINUX			
		if (result > 0) {
			data.resize(data.size() + result);
			memcpy(&(data[0]), storageBuffer.getDataPtr(), result);
			return ReceiveFromResult{ Buffer(std::move(data)), std::nullopt };
		}
		else if (result == 0) {
			// disconnect
			return ReceiveFromResult{ std::nullopt, 0 };
		}
		else {
			// error
#ifdef _WINDOWS
			int error = WSAGetLastError();
			if (error == WSAEWOULDBLOCK) return {};
#endif // _WINDOWS
#ifdef _LINUX
			int error = errno;
			if (error == EWOULDBLOCK) return {};
#endif // _LINUX
			std::cout << "recv() failed with error code " << error << std::endl;
			return ReceiveFromResult{ std::nullopt, error };
		}
	}

	std::optional<SocketTCP> acceptConnectionRequest(SocketTCP& socket)
	{
		SocketTCP newSocket{};
#ifdef _WINDOWS
		int addrLen = sizeof(sockaddr_in);
		newSocket.sock = accept(socket.sock, (sockaddr*)&newSocket.addr, &addrLen);
		if (newSocket.sock == -1) {
			std::cout << "accept() failed with errorcode " << WSAGetLastError() << std::endl;
#endif // _WINDOWS
#ifdef _LINUX
		unsigned int addrLen = sizeof(sockaddr_in);
		newSocket.sock = accept(socket.sock, (sockaddr*)&newSocket.addr, &addrLen);
		if (newSocket.sock == -1) {
			std::cout << "accept() failed with error " << errno << " " << strerror(errno) << std::endl;
#endif // _LINUX
			return std::nullopt;
		}
		newSocket.valid = true;
		return std::move(newSocket);
	}

	SocketTCP::SocketTCP()
		: sock(-1), addr{}, valid{ false } {}

	SocketTCP::~SocketTCP()
	{
		if (valid) {
#ifdef _WINDOWS
			int result = closesocket(sock);
			if (result == -1) std::cout << "closesocket() failed with errorcode " << WSAGetLastError() << std::endl;
#endif // _WINDOWS
#ifdef _LINUX
			int result = close(sock);
			if (result == -1) std::cout << "close(sock) failed with error " << errno << " " << strerror(errno) << std::endl;
#endif // _LINUX
		}
		//else {
		//	// DEBUG
		//	std::cout << "destroyed invalid socket!" << std::endl;
		//}
	}

	SocketTCP::SocketTCP(SocketTCP&& other) noexcept
		: sock(other.sock), addr(other.addr), valid(other.valid)
	{
		other.valid = false;
	}

	SocketTCP& SocketTCP::operator=(SocketTCP&& other) noexcept
	{
		if (valid) {
#ifdef _WINDOWS
			closesocket(sock);
#endif // _WINDOWS
#ifdef _LINUX
			close(sock);
#endif // _LINUX
		}
		sock = other.sock;
		addr = other.addr;
		valid = other.valid;
		other.valid = false;
		return *this;
	}

	bool waitUntilWritable(const SocketTCP& socket, int timeoutMs)
	{
		pollfd fd{};
		fd.fd = socket.sock;
		fd.events = POLLOUT;
#ifdef _WINDOWS
		return WSAPoll(&fd, 1, timeoutMs) > 0;
#endif
#ifdef _LINUX
		return poll(&fd, 1, timeoutMs) > 0;
#endif
	}

}