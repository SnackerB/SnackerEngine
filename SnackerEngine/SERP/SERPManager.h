#pragma once

#include "Network/SERP/SERPEndpoint.h"

#include <atomic>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <utility>

namespace SnackerEngine
{
	/// A SERPManager represents the engine's connection with the network. It is used to communicate with other clients 
	/// running SnackerEngine over the SERP server
	/// All public functions must be called from the main thread. The maps containing messages have no mutex, and the 
	/// network thread is only used internally.
	class SERPManager
	{
	public:
		/// Class that represents a pending response. An object of this class is returned by the SERPManager for every request made.
		/// If the request is answered or times out, the status of the pendingResponse object is updated (and the potential response 
		/// can be obtained).
		class PendingResponse
		{
		public:
			/// Enum representing the state of the response
			enum class Status {
				PENDING,	/// Response is still pending
				TIMEOUT,	/// Response timed out
				OBTAINED,	/// Response was obtained and can be accessed with getResponse()
			};
		private:
			friend class SERPManager;
			/// State of a PendingResponse, which is shared with the SERPManager.
			struct State
			{
				Status status = Status::PENDING;
				std::unique_ptr<SERPResponse> response = nullptr;
			};
			/// State of this pendingResponse
			std::shared_ptr<State> state;
			/// Constructor
			explicit PendingResponse(std::shared_ptr<State> state)
				: state{ std::move(state) } {}
		public:
			/// Getters
			Status getStatus() const { return state->status; }
			/// Returns a reference to the response. This should ONLY be called when getStatus() returns
			/// Status::OBTAINED, since there is no response otherwise.
			const SERPResponse& getResponse() const { return *state->response; }
		};
	private:
		/// Class that represents a sent request. Each request that is sent by this SERPManager produces a SentRequest entry in the
		/// SentRequest map. If no response is obtained after a certain time, the request is sent again, up to a given number of 
		/// repetitions. Per default, the request is sent up to two times (repetitions = 1), but an arbitrary amount of repetitions can be 
		/// chosen as an implementation of "safe send". If after all repetitions still no response was obtained, the message is 
		/// considered as timeout. After a response is obtained or a timeout occurs, the corresponding PendingResponse State objects 
		/// are updated.
		struct SentRequest
		{
			unsigned repetitionsLeft;
			double timeBetweenResend;
			double timeUntilResend;
			std::unique_ptr<SERPRequest> request;
			/// We need a map for storing pendingResponse states because of possibility of multisend!
			/// The keys are the SERPIDs of the response senders.
			std::unordered_map<std::uint16_t, std::shared_ptr<PendingResponse::State>> pendingResponseStates;
		};
		/// Class that represents a received request, and the response with which it is answered. 
		/// Each request that is processed creates a received request instance, with at first 
		/// response = nullptr (meaning request was received, but not yet answered). After the request
		/// is handled and a response was sent, response stores the response as a resend might be needed.
		/// After timeUntilRemoval has passed, received requests are cleared by the main thread (in update()).
		struct ReceivedRequest
		{
			double timeUntilRemoval;
			/// response = nullptr means "received the request, but was not answered yet"
			std::unique_ptr<SERPResponse> response;
		};
		/// Enum for the state of the connection to the server.
		enum class ServerConnectionState { DISCONNECTED, WAITING_FOR_ID, CONNECTED };

		/// Network thread
		std::thread networkThread;
		/// Flags for whether the network thread should stop and whether the connection is lost.
		std::atomic_flag networkThreadShouldStop{};
		std::atomic_flag connectionLost{};
		/// Timeout in ms for poll file descriptors. Outgoing messages have to wait for up to this long before they are sent.
		/// Note: Testing showed that Windows may round this up to about 16 ms.
		static constexpr int pollFdTimeoutMs = 5;
		/// The SERP endpoint. While the network thread is running, only that thread may use the endpoint, except for
		/// finalizeAndSerialize(), which can be called from any thread.
		SERPEndpoint endpointSERP;
		/// Inbox (list of incoming messages). This is shared between the main thread and the network thread.
		/// Should be regularly cleared by calling update().
		std::queue<std::unique_ptr<SERPMessage>> inbox;
		std::mutex inboxMutex;
		/// Outbox (list of outgoing, serialized messages to be sent). This is shared between the main thread 
		/// and the network thread. It is regularly emptied by the running network thread.
		std::queue<Buffer> outbox;
		std::mutex outboxMutex;

		/// Current state of the connection
		ServerConnectionState serverConnectionState = ServerConnectionState::DISCONNECTED;
		/// The serpID of this SERPManager. If this is set to zero, no serpID has been received yet.
		SERPID serpID;
		/// Request for serpID, which is sent after connecting to the SERPServer
		std::optional<PendingResponse> serpIDResponse;

		/// Map of all requests that were sent and have not yet received an answer. This map is used to map incoming 
		/// responses to these requests. The key is the messageID of the requests.
		std::unordered_map<std::uint32_t, SentRequest> sentRequests;
		/// Duration (in seconds) for how long received requests are stored in the receivedRequests map.
		/// Must be longer than the timeout of any request that is sent with repetitions. Otherwise, the entry is gone 
		/// when the repetition arrives, and the request is handled twice.
		static constexpr double receivedRequestsTimeout = 10.0;
		/// Map of all requests that were received in recent past. This map is used to quickly resend responses if they 
		/// got lost somewhere and the other client is resending the request. The key consists of the source (upper 32 bits) 
		/// and the messageID (lower 32 bits) of the request.
		std::unordered_map<std::uint64_t, ReceivedRequest> receivedRequests;
		/// Queues of incoming requests. User can register different paths that are listened to. An incoming request is
		/// pushed into the queue with the most specialized path matching the request path. If there is no matching path,
		/// the request is answered with an error message. The queues are filled by update(), and should be checked regularly 
		/// using getIncomingRequests().
		std::unordered_map<std::string, std::deque<std::unique_ptr<SERPRequest>>> incomingRequests;

		/// If this is set to true, every incoming and outgoing message is logged
		bool logMessages = false;
	
		/// Helper function that empties the outbox and calls updateSend() on the SERP endpoint. Should only be called by the network thread
		void handleOutgoingMessages();
		/// Runs the network thread
		void runNetworkThread();
		/// Serializes a message and puts it into the outbox.
		void sendMessage(SERPMessage& message, bool setMessageID);
		/// Handles a received message
		void handleIncomingMessage(std::unique_ptr<SERPMessage>&& message);
		/// Handles an incoming serpRequest
		void handleIncomingRequest(std::unique_ptr<SERPRequest>&& request);
		/// Returns true if the request was already received before. If it was also answered, the response is sent again.
		/// Otherwise, a new entry in the receivedRequests map is created and false is returned.
		bool checkIfAlreadyReceived(const SERPRequest& request);
		/// Handles an incoming serpRequest addressed to the manager (eg. ping request)
		void handleIncomingManagerRequest(const SERPRequest& request);
		/// Handles an incoming serpResponse
		void handleIncomingResponse(std::unique_ptr<SERPResponse>&& response);
		/// Goes through all sentRequests, updates timers, potentially resends requests and handles timeouts.
		void updateSentRequests(double dt);
		/// Updates the timer of all entries in the receivedRequests map and deletes them if necessary
		void updateReceivedRequests(double dt);
	public:
		/// Constructor
		SERPManager() = default;
		/// Destructor. Disconnects from the SERP server (if connected), see disconnect().
		~SERPManager();
		/// Deleted copy constructor and assignment operator
		SERPManager(const SERPManager& other) = delete;
		SERPManager& operator=(const SERPManager& other) = delete;
		/// Deleted move constructor and assignment operator
		SERPManager(SERPManager&& other) = delete;
		SERPManager& operator=(SERPManager&& other) = delete;

		/// Tries to connect to the SERP server. Should be called repeatedly, together with update(), until the result is
		/// either SUCCESS or ERROR. Returns a pair of a ConnectResult and a potential error as a string.
		std::pair<ConnectResult::Result, std::string> connectToSERPServer();
		/// Disconnects from the SERP server (if connected). All pending requests time out. Remaining messages 
		/// are sent before, which can take up to 200 ms.
		void disconnect();
		/// Returns true if the SERPManager is connected to the SERP server and has received its serpID
		bool isConnectedToSERPServer() const { return serverConnectionState == ServerConnectionState::CONNECTED; }
		/// Returns the serpID of this SERPManager, or zero if it is not connected
		SERPID getSerpID() const { return serpID; }
		/// Updates the SERPManager and handles incoming messages. This must be called from the main thread, once per frame.
		void update(double dt);
		/// Sends a request to the client with the given serpID and returns a PendingResponse object that can be used to check
		/// the response or detect a timeout. The timeout (in seconds) counts until the complete response has arrived, so requests with
		/// large responses need a long timeout. If there is no response, the request is sent again up to the given number of repetitions,
		/// waiting for the timeout each time. If the request has the multisend flag set, std::nullopt is returned (call sendRequestMulti() 
		/// instead). Without a connection, the result is directly TIMEOUT.
		std::optional<PendingResponse> sendRequest(std::unique_ptr<SERPRequest>&& request, double timeout = 0.5, unsigned repetitions = 1);
		std::optional<PendingResponse> sendRequest(const SERPRequest& request, double timeout = 0.5, unsigned repetitions = 1);
		/// Sends a request to multiple clients and returns a vector of PendingResponse objects that can be used to check the
		/// responses or detect timeouts. Without any destination, the result is empty. The results are in no particular order.
		std::vector<PendingResponse> sendRequestMulti(std::unique_ptr<SERPRequest>&& request, double timeout = 0.5, unsigned repetitions = 1);
		std::vector<PendingResponse> sendRequestMulti(const SERPRequest& request, double timeout = 0.5, unsigned repetitions = 1);
		/// Registers a path to listen to for incoming requests
		void registerPathForIncomingRequests(const std::string& path);
		/// Removes the given path from the incoming request paths
		void removePathForIncomingRequests(const std::string& path);
		/// Clears all paths for incoming requests
		void clearIncomingRequestPaths();
		/// Returns true if the given path was registered and there are requests in the corresponding queue
		bool areIncomingRequests(const std::string& path) const;
		/// Returns incoming requests queue for the given path, which is empty if there are no new requests. This requires
		/// the given path to be registered before. If the given path was not registered, this function will raise an exception.
		std::deque<std::unique_ptr<SERPRequest>> getIncomingRequests(const std::string& path);
		/// Sends a SERPResponse. If possible, use the first definition of the function, as the second definition makes an
		/// additional copy of the response. Without a connection, nothing is sent.
		void sendResponse(std::unique_ptr<SERPResponse>&& response);
		void sendResponse(const SERPResponse& response);
		/// Getter and setter for logging every incoming and outgoing message
		bool isLogMessages() const { return logMessages; }
		void setLogMessages(bool logMessages) { this->logMessages = logMessages; }
	};

}
