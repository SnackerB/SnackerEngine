#include "TCPEndpoint.h"

namespace SnackerEngine
{

	TCPEndpoint::TCPEndpoint(int port)
		: socket(), storageBuffer(10000)
	{
		resetSocket(port);
	}

	TCPEndpoint::TCPEndpoint(SocketTCP socket)
		: socket(std::move(socket)), storageBuffer(10000)
	{
	}

	bool TCPEndpoint::resetSocket(int port)
	{
		// Close old socket
		socket = SocketTCP{};
		// Create new socket
		std::optional<SocketTCP> result = createSocketTCP(port);
		if (!result.has_value()) return false;
		socket = std::move(result.value());
		if (!setToNonBlocking(socket)) return false;
		return true;
	}

	ConnectResult TCPEndpoint::connectToSERPServer()
	{
		return connectToNonBlocking(socket, getSERPServerAddressTCP());
	}

	ReceiveFromResult TCPEndpoint::receiveData()
	{
		return receiveFromNonBlocking(socket, storageBuffer.getBufferView());
	}

	std::optional<std::size_t> TCPEndpoint::sendData(ConstantBufferView data)
	{
		return sendToNonBlocking(socket, data);
	}

}