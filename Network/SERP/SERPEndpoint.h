#pragma once

#include "Network/TCP/TCPEndpoint.h"
#include "SERP.h"
#include <queue>
#include <atomic>

namespace SnackerEngine
{

	class SERPEndpoint
	{
		/// Maximum content length a message is allowed to have
		unsigned int maxContentLength = 50 * 1000 * 1000; // 50 MB
		/// MessageID for the next message
		std::atomic<std::uint32_t> nextMessageID{ 0 };
		/// The TCP Endpoint through which messages are received and sent
		TCPEndpoint endpointTCP{};
		/// Header of an unfinished to be received message that is yet to be fully parsed
		std::optional<SERPHeader> tempMessageHeader = std::nullopt;
		/// Buffer storing the content of the temporary message to be received
		Buffer tempMessageBuffer{};
		/// StorageBuffer used for storing partial messages
		Buffer storageBuffer{};
		/// Bytes left to parse for the temporary message
		std::size_t tempMessageBytesLeftToParse = 0;
		/// Queue of messages to be sent
		std::queue<Buffer> messagesToBeSent{};
		/// Number of bytes of the current messages that were already sent
		std::size_t sentBytes{ 0 };
		/// Helper function that parses as many messages as possible from the given buffer. Returns pointers to all fully parsed messages.
		/// If a message is only partially obtained, it is placed in the tempMessageHeader and tempMessageBuffer member variables. If at 
		/// any point an error occurs, eg. an invalid header is parsed, the parsing is aborted and std::nullopt is returned. This should 
		/// lead to a disconnect. After this function is called, the buffer can be emptied as all messages have been extracted. If at the 
		/// end of parsing there remains a buffer that is smaller than a SERPHeader, the buffer is returned and must be saved for the next 
		/// call of this function.
		std::optional<std::pair<std::vector<std::unique_ptr<SERPMessage>>, ConstantBufferView>> parseMessages(ConstantBufferView buffer);
	public:
		/// Constructor
		SERPEndpoint() = default;
		explicit SERPEndpoint(SocketTCP socket)
			: endpointTCP(std::move(socket)) {}
		/// Resets the endpoint: Kills the active connection and discards all partially received and unsent messages.
		/// Must not be called while another thread is using this endpoint.
		bool reset();
		/// Returns a reference to the underlying TCP Endpoint
		TCPEndpoint& getTCPEndpoint() { return endpointTCP; };
		/// Tries to connect to SERP server
		ConnectResult connectToSERPServer() { return endpointTCP.connectToSERPServer(); }
		/// Tries to receive messages through the endpoint. If std::nullopt is returned, this means there was an error when receiving.
		std::optional<std::vector<std::unique_ptr<SERPMessage>>> receiveMessages();
		/// Helper function that finalizes and serializes a message. Safe to call from any thread.
		Buffer finalizeAndSerialize(SERPMessage& message, bool setMessageID = true);
		/// Helper function that queues an already-serialized message. Sender thread only.
		void sendSerializedMessage(Buffer&& buffer);
		/// Returns true if there are still (partly) unsent messages in the queue, in which case updateSend() should be called
		bool hasUnsentMessages() { return !messagesToBeSent.empty(); }
		/// Getters
		unsigned int getMaxContentLength() const { return maxContentLength; }
		/// Setters
		void setMaxContentLength(unsigned int maxContentLength) { this->maxContentLength = maxContentLength; }
		/// Performs as many unblocking send calls as possible, trying to process the messagesToBeSent queue. Should be called regularly.
		void updateSend();
	};

}
