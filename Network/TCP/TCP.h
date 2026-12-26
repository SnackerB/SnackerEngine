#pragma once

#include "Utility/Buffer.h"

#include <optional>
#ifdef _WINDOWS
#include <winsock2.h>
#endif
#ifdef _LINUX
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#endif

#ifdef ERROR
#undef ERROR
#endif

#ifdef DELETE
#undef DELETE
#endif

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

namespace SnackerEngine
{

	struct SocketTCP {
#ifdef _WINDOWS
		SOCKET sock;
#endif
#ifdef _LINUX
		int sock;
#endif
		sockaddr_in addr;
		bool valid;
		/// Constructor
		SocketTCP();
		/// Destructor
		~SocketTCP();
		/// Copy constructor and assignment operator
		SocketTCP(const SocketTCP& other) noexcept = delete;
		SocketTCP& operator=(const SocketTCP& other) noexcept = delete;
		// Move constructor and assignment operator
		SocketTCP(SocketTCP&& other) noexcept;
		SocketTCP& operator=(SocketTCP&& other) noexcept;
	};

	/// Sets the IP Address of the SERP server, eg. "127.0.0.1". Returns false if the address is
	/// invalid, in which case the old one is kept. Must be called before connecting to the server.
	bool setSERPServerIPAddress(std::string_view address);

	/// Returns the port number of the SERP server in host byte order
	int getSERPServerPort();
	/// Returns the port number of the SERP server incomingDataRequest socket in host byte order
	int getSERPServerDataPort();
	/// Returns the address of the SERP server
	sockaddr_in getSERPServerAddressTCP();

	/// Compares two sockaddr_in and returns true when they are equal
	bool compare(const sockaddr_in& addr1, const sockaddr_in& addr2);

	/// Converts a sockaddr_in to a readable "IP:port" string. IPv4 only.
	std::string addressToString(const sockaddr_in& addr);

	/// Creates a blocking TCP socket and binds it to the given port.
	/// If port is set to zero, the system will choose the port number.
	std::optional<SocketTCP> createSocketTCP(int port = 0);

	/// Sets the given socket to non-blocking. Returns true on success
	bool setToNonBlocking(SocketTCP& socket);

	/// Marks the given socket as "listening", such that it can be used to
	/// accept incoming connection requests
	bool markAsListen(SocketTCP& socket, int backlog_queue_size = 10);

	/// Tries to connect the given socket to the given address
	/// Returns true on success. This is a blocking operation
	bool connectTo(SocketTCP& socket, const sockaddr_in& addr);

	/// Struct for the result of a non blocking connect
	struct ConnectResult
	{
		enum class Result
		{
			SUCCESS,
			ERROR,
			PENDING,
		};
		Result result;
		int error;
	};

	/// Tries to connect the given socket to the given address
	ConnectResult connectToNonBlocking(SocketTCP& socket, const sockaddr_in& addr);

	/// Tries to send data through the given socket.
	/// This is a blocking operation
	bool sendTo(const SocketTCP& socket, ConstantBufferView buffer);

	/// Tries to send data through the given socket, without blocking.
	/// Returns the number of bytes sent, or std::nullopt if the connection is broken.
	std::optional<std::size_t> sendToNonBlocking(const SocketTCP& socket, ConstantBufferView buffer);

	/// struct returned by receiveFrom()
	struct ReceiveFromResult
	{
		std::optional<Buffer> buffer;
		std::optional<int> error; // error = 0 means that the socket was disconnected.
	};

	/// Tries to receive data from the given socket.
	/// This is a blocking operation. Data will first be transferred
	/// to the intermediate storageBuffer.
	ReceiveFromResult receiveFrom(const SocketTCP& socket, BufferView storageBuffer);

	/// Tries to receive data from the given socket, without blocking.
	/// Data will first be transferred to the intermediate storageBuffer.
	ReceiveFromResult receiveFromNonBlocking(const SocketTCP& socket, BufferView storageBuffer);

	/// Accepts a connection request on the given socket. The given socket should
	/// be marked as listening. The returned TCP socket can be used to
	/// communicate over the newly created connection. An empty optional is returned
	/// if something went wrong.	
	std::optional<SocketTCP> acceptConnectionRequest(SocketTCP& socket);

	/// Waits until data can be sent through the socket, or until the timeout (in ms) 
	/// is over
	bool waitUntilWritable(const SocketTCP& socket, int timeoutMs);

}