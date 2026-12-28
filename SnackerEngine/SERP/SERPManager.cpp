#include "SERPManager.h"
#include "Core/Log.h"
#include "Utility/Timer.h"

#include <chrono>
#ifdef _LINUX
#include <poll.h>
#endif // _LINUX
#include <stdexcept>

namespace SnackerEngine
{
	/// Helper function that computes the key into the receivedRequests map.
	static std::uint64_t getReceivedRequestKey(std::uint16_t source, std::uint32_t messageID)
	{
		return (std::uint64_t(source) << 32) | messageID;
	}

	/// Helper function that waits until one of the requested events occurs or the timeout (in ms) is over.
	static int pollSocket(pollfd& pollFd, int timeoutMs)
	{
#ifdef _WINDOWS
		return WSAPoll(&pollFd, 1, timeoutMs);
#endif // _WINDOWS
#ifdef _LINUX
		return poll(&pollFd, 1, timeoutMs);
#endif // _LINUX
	}

	void SERPManager::handleOutgoingMessages()
	{
		std::queue<Buffer> messages;
		{
			std::lock_guard lock(outboxMutex);
			std::swap(messages, outbox);
		}
		while (!messages.empty()) {
			endpointSERP.sendSerializedMessage(std::move(messages.front()));
			messages.pop();
		}
		// Continue with messages that could only be sent partly before
		endpointSERP.updateSend();
	}

	void SERPManager::runNetworkThread()
	{
		// Create poll file descriptor
		pollfd pollFd{};
		pollFd.fd = endpointSERP.getTCPEndpoint().getSocket().sock;
		while (!networkThreadShouldStop.test()) {
			// Wait until data has arrived, unsent data can be sent, or the timeout is over
			pollFd.events = endpointSERP.hasUnsentMessages() ? (POLLIN | POLLOUT) : POLLIN;
			int result = pollSocket(pollFd, pollFdTimeoutMs);
			// Check for data first (There can be data left even when server closed connection)
			if (result > 0 && (pollFd.revents & POLLIN)) {
				std::optional<std::vector<std::unique_ptr<SERPMessage>>> messages = endpointSERP.receiveMessages();
				if (!messages.has_value()) {
					connectionLost.test_and_set();
					return;
				}
				if (!messages->empty()) {
					std::lock_guard lock(inboxMutex);
					for (auto& message : *messages) inbox.push(std::move(message));
				}
			}
			else if (result < 0 || (pollFd.revents & (POLLERR | POLLHUP | POLLNVAL))) {
				// There was an error, or the server has closed the connection
				connectionLost.test_and_set();
				return;
			}
			// Handle outgoing messages
			handleOutgoingMessages();
		}
		// disconnect() was called: Send the remaining messages, then wait until the server has closed the connection.
		// This takes at most 200 ms. Messages that still arrive are discarded.
		handleOutgoingMessages();
		bool sendingFinished = false;
		auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
		while (std::chrono::steady_clock::now() < end) {
			if (!sendingFinished && !endpointSERP.hasUnsentMessages()) {
				// Tell the server that nothing more will be sent
#ifdef _WINDOWS
				shutdown(pollFd.fd, SD_SEND);
#endif // _WINDOWS
#ifdef _LINUX
				shutdown(pollFd.fd, SHUT_WR);
#endif // _LINUX
				sendingFinished = true;
			}
			pollFd.events = sendingFinished ? POLLIN : (POLLIN | POLLOUT);
			int result = pollSocket(pollFd, pollFdTimeoutMs);
			if (result > 0 && (pollFd.revents & POLLIN)) {
				if (!endpointSERP.receiveMessages().has_value()) return;
			}
			else if (result < 0 || (pollFd.revents & (POLLERR | POLLHUP | POLLNVAL))) return;
			endpointSERP.updateSend();
		}
	}

	void SERPManager::sendMessage(SERPMessage& message, bool setMessageID)
	{
		Buffer buffer = endpointSERP.finalizeAndSerialize(message, setMessageID);
		if (buffer.size() > SERPHeader::serializedSize + endpointSERP.getMaxContentLength()) {
			errorLogger << LOGGER::BEGIN << "message is too large to be sent (" << buffer.size() << " bytes)" << LOGGER::ENDL;
			return;
		}
		std::lock_guard lock(outboxMutex);
		outbox.push(std::move(buffer));
	}

	void SERPManager::handleIncomingMessage(std::unique_ptr<SERPMessage>&& message)
	{
		if (message->getHeader().getMultiSendFlag()) {
			warningLogger << LOGGER::BEGIN << "Received message with multiple destinations!" << LOGGER::ENDL;
		}
		else {
			if (message->isRequest()) {
				handleIncomingRequest(std::unique_ptr<SERPRequest>(static_cast<SERPRequest*>(message.release())));
			}
			else {
				handleIncomingResponse(std::unique_ptr<SERPResponse>(static_cast<SERPResponse*>(message.release())));
			}
		}
	}

	void SERPManager::handleIncomingRequest(std::unique_ptr<SERPRequest>&& request)
	{
		if (logMessages) infoLogger << LOGGER::BEGIN << "Received the following request at time [" << getCurrentTimeAsString() << "]: " << to_string(*request) << LOGGER::ENDL;
		if (checkIfAlreadyReceived(*request)) return;
		if (request->getHeader().destination != serpID) {
			warningLogger << LOGGER::BEGIN << "received incoming request with wrong destinationID!" << LOGGER::ENDL;
			sendResponse(std::make_unique<SERPResponse>(*request, ResponseStatusCode::BAD_REQUEST, Buffer("destinationID did not match serpID!")));
		}
		else {
			// Sort message in the correct queue, based on the path
			std::vector<std::string> path = SERPRequest::splitTargetPath(request->target);
			if (path.empty()) {
				handleIncomingManagerRequest(*request);
			}
			else {
				// Sort into correct queue
				std::deque<std::unique_ptr<SERPRequest>>* bestResult = nullptr;
				std::string currentPath = "";
				for (unsigned i = 0; i < path.size(); ++i) {
					currentPath.append("/");
					currentPath.append(path[i]);
					auto it = incomingRequests.find(currentPath);
					if (it != incomingRequests.end()) {
						bestResult = &it->second;
					}
				}
				if (bestResult) bestResult->push_back(std::move(request));
				else handleIncomingManagerRequest(*request);
			}
		}
	}

	bool SERPManager::checkIfAlreadyReceived(const SERPRequest& request)
	{
		std::uint64_t receivedRequestKey = getReceivedRequestKey(request.getHeader().source, request.getHeader().messageID);
		auto it = receivedRequests.find(receivedRequestKey);
		if (it != receivedRequests.end()) {
			if (it->second.response) {
				// Send response again
				sendMessage(*it->second.response, false);
				if (logMessages) infoLogger << LOGGER::BEGIN << "Resent the following response at time [" << getCurrentTimeAsString() << "]: " << to_string(*it->second.response) << LOGGER::ENDL;
			}
			return true;
		}
		else {
			// Insert new ReceivedRequest instance
			receivedRequests.insert(std::make_pair<>(receivedRequestKey, ReceivedRequest{ receivedRequestsTimeout, nullptr }));
			return false;
		}
	}

	void SERPManager::handleIncomingManagerRequest(const SERPRequest& request)
	{
		if (request.getRequestStatusCode() == RequestStatusCode::GET && request.target == "/ping") {
			sendResponse(std::make_unique<SERPResponse>(request, ResponseStatusCode::OK));
		}
		else {
			warningLogger << LOGGER::BEGIN << "received request with unknown path \"" << request.target << "\"" << LOGGER::ENDL;
			sendResponse(std::make_unique<SERPResponse>(request, ResponseStatusCode::NOT_FOUND, Buffer("path " + request.target + " was not found!")));
		}
	}

	void SERPManager::handleIncomingResponse(std::unique_ptr<SERPResponse>&& response)
	{
		if (logMessages) infoLogger << LOGGER::BEGIN << "Received the following response at time [" << getCurrentTimeAsString() << "]: " << to_string(*response) << LOGGER::ENDL;
		auto it = sentRequests.find(response->getHeader().messageID);
		if (it != sentRequests.end()) {
			auto itSource = it->second.pendingResponseStates.find(response->getHeader().source);
			if (itSource != it->second.pendingResponseStates.end()) {
				// This client has answered. Do not send the request to it again
				it->second.request->removeDestination(response->getHeader().source);
				itSource->second->response = std::move(response);
				itSource->second->status = PendingResponse::Status::OBTAINED;
				it->second.pendingResponseStates.erase(itSource);
				if (it->second.pendingResponseStates.empty()) sentRequests.erase(it);
			}
			else {
				warningLogger << LOGGER::BEGIN << "received response with messageID " << response->getHeader().messageID << " from client with SERPID \"" << response->getHeader().source << "\", although the request was not sent to this client (probable cause: late or repeated response)." << LOGGER::ENDL;
			}
		}
		else {
			warningLogger << LOGGER::BEGIN << "received response with unknown messageID " << response->getHeader().messageID << ", i.e. without matching sent request (probable cause: late or repeated response)." << LOGGER::ENDL;
		}
	}

	void SERPManager::updateSentRequests(double dt)
	{
		auto it = sentRequests.begin();
		while (it != sentRequests.end()) {
			// Advance time
			it->second.timeUntilResend -= dt;
			if (it->second.timeUntilResend <= 0.0) {
				if (it->second.repetitionsLeft > 0) {
					// Resend the request
					it->second.repetitionsLeft -= 1;
					it->second.timeUntilResend = it->second.timeBetweenResend; // Note: We use "=" to account for laggy frames.
					sendMessage(*it->second.request, false);
					if (logMessages) infoLogger << LOGGER::BEGIN << "Resent the following message at time [" << getCurrentTimeAsString() << "], " << it->second.repetitionsLeft << " repetitions remaining: " << to_string(*it->second.request) << LOGGER::ENDL;
				}
				else {
					// Request has timed out. Set states to timeout and delete.
					for (auto& it2 : it->second.pendingResponseStates) it2.second->status = PendingResponse::Status::TIMEOUT;
					it = sentRequests.erase(it);
					continue;
				}
			}
			it++;
		}
	}

	void SERPManager::updateReceivedRequests(double dt)
	{
		auto it = receivedRequests.begin();
		while (it != receivedRequests.end()) {
			it->second.timeUntilRemoval -= dt;
			if (it->second.timeUntilRemoval <= 0.0) it = receivedRequests.erase(it);
			else it++;
		}
	}

	SERPManager::~SERPManager()
	{
		disconnect();
	}

	std::pair<ConnectResult::Result, std::string> SERPManager::connectToSERPServer()
	{
		switch (serverConnectionState) {
		case ServerConnectionState::DISCONNECTED:
		{
			ConnectResult result = endpointSERP.connectToSERPServer();
			if (result.result == ConnectResult::Result::PENDING) return { ConnectResult::Result::PENDING, "" };
			if (result.result == ConnectResult::Result::ERROR) {
				endpointSERP.reset();
				return { ConnectResult::Result::ERROR, "Connecting to SERP server failed with error code " + to_string(result.error) };
			}
			// Connected: Start the network thread and ask for the SERPID
			networkThreadShouldStop.clear();
			connectionLost.clear();
			networkThread = std::thread(&SERPManager::runNetworkThread, this);
			serverConnectionState = ServerConnectionState::WAITING_FOR_ID;
			serpIDResponse = sendRequest(std::make_unique<SERPRequest>(SERPID::SERVER_ID, RequestStatusCode::GET, "/serpID"));
			return { ConnectResult::Result::PENDING, "" };
		}
		case ServerConnectionState::WAITING_FOR_ID:
		{
			std::string error;
			if (!serpIDResponse.has_value()) error = "request for SERPID could not be sent.";
			else if (connectionLost.test()) error = "connection was lost.";
			else if (serpIDResponse->getStatus() == PendingResponse::Status::PENDING) return { ConnectResult::Result::PENDING, "" };
			else if (serpIDResponse->getStatus() == PendingResponse::Status::TIMEOUT) error = "timeout while waiting for SERPID.";
			else if (serpIDResponse->getResponse().getResponseStatusCode() != ResponseStatusCode::OK) error = "server sent invalid message.";
			else {
				std::string content = serpIDResponse->getResponse().content.to_string();
				auto result = from_string<SERPID>(content);
				if (result.has_value()) {
					serpID = result.value();
					serpIDResponse = std::nullopt;
					serverConnectionState = ServerConnectionState::CONNECTED;
					return { ConnectResult::Result::SUCCESS, "" };
				}
				error = "server sent invalid SERPID \"" + content + "\".";
			}
			disconnect();
			return { ConnectResult::Result::ERROR, "Connecting to SERP server failed, " + error };
		}
		case ServerConnectionState::CONNECTED:
		{
			return { ConnectResult::Result::SUCCESS , "" };
		}
		}
		// This line is unreachable.
		return { ConnectResult::Result::ERROR, "" };
	}
	
	void SERPManager::disconnect()
	{
		if (serverConnectionState == ServerConnectionState::DISCONNECTED) return;
		// Stop the network thread. After this, no locks are needed anymore.
		networkThreadShouldStop.test_and_set();
		networkThread.join();
		endpointSERP.reset();
		// Clear inbox and outbox
		inbox = {};
		outbox = {};
		// All pending requests time out
		for (auto& [messageID, sentRequest] : sentRequests) {
			for (auto& [source, state] : sentRequest.pendingResponseStates) state->status = PendingResponse::Status::TIMEOUT;
		}
		sentRequests.clear();
		receivedRequests.clear();
		// Discard old requests, but keep the registered paths
		for (auto& [path, requests] : incomingRequests) requests.clear();
		serpID = SERPID(0);
		serpIDResponse = std::nullopt;
		if (serverConnectionState != ServerConnectionState::CONNECTED) {
			// Cancel a connection attempt that is still running
			endpointSERP.reset();
			return;
		}
		serverConnectionState = ServerConnectionState::DISCONNECTED;
	}

	void SERPManager::update(double dt)
	{
		// Check this before emptying the inbox, so that no message is lost that arrived right 
		// before the connection was lost
		bool isConnectionLost = connectionLost.test();
		// Process inbox
		std::queue<std::unique_ptr<SERPMessage>> messages;
		{
			std::lock_guard lock(inboxMutex);
			std::swap(messages, inbox);
		}
		while (!messages.empty()) {
			handleIncomingMessage(std::move(messages.front()));
			messages.pop();
		}
		// Disconnect if connection was lost
		if (isConnectionLost && serverConnectionState == ServerConnectionState::CONNECTED) {
			disconnect();
			return;
		}
		// Update timers
		updateSentRequests(dt);
		updateReceivedRequests(dt);
	}

	std::optional<SERPManager::PendingResponse> SERPManager::sendRequest(std::unique_ptr<SERPRequest>&& request, double timeout, unsigned repetitions)
	{
		// If we are not connected, return an immediate timeout
		if (serverConnectionState == ServerConnectionState::DISCONNECTED) return PendingResponse(std::make_shared<PendingResponse::State>(PendingResponse::Status::TIMEOUT, nullptr));
		// Check if the message has the multisend flag set (not allowed in sendRequest)
		if (request->getHeader().getMultiSendFlag()) {
			errorLogger << LOGGER::BEGIN << "Tried to send a request to multiple clients via sendRequest(). Use sendRequestMulti() instead." << LOGGER::ENDL;
			return std::nullopt;
		}
		request->getHeader().source = serpID;
		sendMessage(*request, true);
		// Construct pendingResponse object
		auto pendingResponseState = std::make_shared<PendingResponse::State>(PendingResponse::Status::PENDING, nullptr);
		PendingResponse pendingResponse(pendingResponseState);
		std::unordered_map<std::uint16_t, std::shared_ptr<PendingResponse::State>> tempMap;
		tempMap.insert(std::make_pair<>(request->getHeader().getDestination(), pendingResponseState));
		if (logMessages) infoLogger << LOGGER::BEGIN << "Sent the following message at time [" << getCurrentTimeAsString() << "]: " << to_string(*request) << LOGGER::ENDL;
		std::uint32_t messageID = request->getHeader().messageID;
		sentRequests.insert(std::make_pair<>(messageID, SentRequest{ repetitions, timeout, timeout, std::move(request), std::move(tempMap) }));
		return pendingResponse;
	}

	std::optional<SERPManager::PendingResponse> SERPManager::sendRequest(const SERPRequest& request, double timeout, unsigned repetitions)
	{
		return sendRequest(std::make_unique<SERPRequest>(request), timeout, repetitions);
	}
	
	std::vector<SERPManager::PendingResponse> SERPManager::sendRequestMulti(std::unique_ptr<SERPRequest>&& request, double timeout, unsigned repetitions)
	{
		// If we are not connected, return an immediate timeout
		if (serverConnectionState == ServerConnectionState::DISCONNECTED) {
			std::size_t count = request->getHeader().getMultiSendFlag() ? request->getDestinations().size() : 1;
			std::vector<PendingResponse> pendingResponses;
			for (std::size_t i = 0; i < count; ++i) pendingResponses.push_back(PendingResponse(std::make_shared<PendingResponse::State>(PendingResponse::Status::TIMEOUT, nullptr)));
			return pendingResponses;
		}
		if (!request->getHeader().getMultiSendFlag()) {
			std::optional<PendingResponse> pendingResponse = sendRequest(std::move(request), timeout, repetitions);
			if (pendingResponse.has_value()) return { pendingResponse.value()};
		}
		else if (!request->getDestinations().empty()) {
			request->getHeader().source = serpID;
			sendMessage(*request, true);
			// Construct pendingResponse objects
			std::vector<PendingResponse> pendingResponses;
			std::unordered_map<std::uint16_t, std::shared_ptr<PendingResponse::State>> tempMap;
			for (std::uint16_t destination : request->getDestinations()) {
				auto pendingResponseState = std::make_shared<PendingResponse::State>(PendingResponse::Status::PENDING, nullptr);
				pendingResponses.push_back(PendingResponse(pendingResponseState));
				tempMap.insert(std::make_pair<>(destination, pendingResponseState));
			}
			if (logMessages) infoLogger << LOGGER::BEGIN << "Sent the following message at time [" << getCurrentTimeAsString() << "]: " << to_string(*request) << LOGGER::ENDL;
			std::uint32_t messageID = request->getHeader().messageID;
			sentRequests.insert(std::make_pair<>(messageID, SentRequest{ repetitions, timeout, timeout, std::move(request), std::move(tempMap) }));
			return pendingResponses;
		}
		// Something went wrong, return an empty vector
		return {};
	}
	
	std::vector<SERPManager::PendingResponse> SERPManager::sendRequestMulti(const SERPRequest& request, double timeout, unsigned repetitions)
	{
		return sendRequestMulti(std::make_unique<SERPRequest>(request), timeout, repetitions);
	}
	
	void SERPManager::registerPathForIncomingRequests(const std::string& path)
	{
		incomingRequests.try_emplace(path);
	}
	
	void SERPManager::removePathForIncomingRequests(const std::string & path)
	{
		incomingRequests.erase(path);
	}
	
	void SERPManager::clearIncomingRequestPaths()
	{
		incomingRequests.clear();
	}
	
	bool SERPManager::areIncomingRequests(const std::string & path) const
	{
		auto it = incomingRequests.find(path);
		if (it == incomingRequests.end()) return false;
		return !it->second.empty();
	}
	
	std::deque<std::unique_ptr<SERPRequest>> SERPManager::getIncomingRequests(const std::string& path)
	{
		auto it = incomingRequests.find(path);
		if (it == incomingRequests.end()) {
			throw std::out_of_range("\"" + path + "\" was not a registered path!");
		}
		std::deque<std::unique_ptr<SERPRequest>> result = std::move(it->second);
		it->second = std::deque<std::unique_ptr<SERPRequest>>();
		return result;
	}
	
	void SERPManager::sendResponse(std::unique_ptr<SERPResponse>&& response)
	{
		// Don't send the response if we are not connected
		if (serverConnectionState == ServerConnectionState::DISCONNECTED) return;
		response->getHeader().source = serpID;
		sendMessage(*response, false);
		if (logMessages) infoLogger << LOGGER::BEGIN << "Sent the following message at time [" << getCurrentTimeAsString() << "]: " << to_string(*response) << LOGGER::ENDL;
		std::uint64_t key = getReceivedRequestKey(response->getHeader().destination, response->getHeader().messageID);
		auto it = receivedRequests.find(key);
		if (it == receivedRequests.end()) warningLogger << LOGGER::BEGIN << "Sent a response to an unknown request." << LOGGER::ENDL;
		else if (it->second.response != nullptr) warningLogger << LOGGER::BEGIN << "Sent a response to a request that was already answered." << LOGGER::ENDL;
		else {
			it->second.response = std::move(response);
			// Restart the timer
			it->second.timeUntilRemoval = receivedRequestsTimeout;
		}
	}
	
	void SERPManager::sendResponse(const SERPResponse & response)
	{
		sendResponse(std::make_unique<SERPResponse>(response));
	}
}