#pragma once
#include "Utility/Buffer.h"
#include "TCP.h"

namespace SnackerEngine
{

	class TCPEndpoint
	{
		/// A TCP Endpoint handles a single socket through which data can be received and sent.
		/// Designed for non-blocking sockets, but may also work with blocking sockets.
		SocketTCP socket;
		/// Buffer for saving temporary data
		Buffer storageBuffer;
	public:
		/// Constructor
		explicit TCPEndpoint(int port = 0);
		explicit TCPEndpoint(SocketTCP socket);
		/// Resets the socket. Kills active connection. Returns false when creating a new socket fails.
		bool resetSocket(int port = 0);
		/// Tries to connect to the SERP server. Can be called repeatedly until the answer is either
		/// SUCCESS or ERROR. After ERROR, the socket must be reset before trying again.
		ConnectResult connectToSERPServer();
		/// Tries to receive data from the socket. Returns a buffer containing the received data.
		/// If an error occurred, the corresponding member of ReceiveFromResult is set.
		ReceiveFromResult receiveData();
		/// Tries to send data through the socket. Returns the number of bytes sent, or std::nullopt
		/// if the connection is broken.
		std::optional<std::size_t> sendData(ConstantBufferView data);
		/// Getters
		const SocketTCP& getSocket() const { return socket; }
		SocketTCP& getSocket() { return socket; }
		/// Setters
		void setSocket(SocketTCP&& socket) { this->socket = std::move(socket); }
	};

}