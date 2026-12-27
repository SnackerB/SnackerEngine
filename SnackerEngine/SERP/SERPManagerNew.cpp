#include "SERP/SERPManager.h"
#include "SERPManagerNew.h"

namespace SnackerEngine
{
	/// Helper function that computes the key into the receivedRequests map.
	static std::uint64_t getReceivedRequestKey(std::uint16_t source, std::uint32_t messageID)
	{
		return (std::uint64_t(source) << 32) | messageID;
	}

	void SERPManager2::runNetworkThread()
	{
	}

	void SERPManager2::sendMessage(SERPMessage & message, bool setMessageID)
	{
	}

	void SERPManager2::handleIncomingMessage(std::unique_ptr<SERPMessage> && message)
	{
	}

	void SERPManager2::handleIncomingRequest(std::unique_ptr<SERPRequest> && request)
	{
	}

	bool SnackerEngine::SERPManager2::checkIfAlreadyReceived(const SERPRequest& request)
	{
		auto it = receivedRequests.find(getReceivedRequestKey(request.getHeader().source, request.getHeader().messageID));


		std::shared_ptr<SERPResponse> responseToResend = nullptr;
		{
			// Acquire lock
			std::lock_guard lock(sentResponsesMutex);
			// Look for sentResponse with the messageID
			auto it = sentResponses.find(request.getHeader().messageID);
			if (it != sentResponses.end()) {
				for (auto& response : it->second) {
					if (response.response->getHeader().destination == request.getHeader().source) {
						responseToResend = response.response;
						break;
					}
				}
			}
		}
		if (!responseToResend) return false;
		// Resend the response. Bypass sendResponse, since the response is already in the map!
		sendMessage(responseToResend);
		return true;
	}

	void SERPManager2::handleIncomingManagerRequest(const SERPRequest & request)
	{
	}

	void SERPManager2::handleIncomingResponse(std::unique_ptr<SERPResponse> && response)
	{
	}

	void SERPManager2::updateSentRequests(double dt)
	{
	}

	void SERPManager2::updateReceivedRequests(double dt)
	{
	}

	SERPManager2::~SERPManager2()
	{
	}

	ConnectResult SERPManager2::connectToSERPServer()
	{
		return ConnectResult();
	}
	
	void SERPManager2::disconnect()
	{
	}

	void SERPManager2::update(double dt)
	{
	}

	std::optional<PendingResponse> SERPManager2::sendRequest(std::unique_ptr<SERPRequest>&& request, double timeout, unsigned repetitions)
	{
		return std::optional<PendingResponse>();
	}

	std::optional<PendingResponse> SERPManager2::sendRequest(const SERPRequest& request, double timeout, unsigned repetitions)
	{
		return std::optional<PendingResponse>();
	}
	
	std::vector<PendingResponse> SERPManager2::sendRequestMulti(std::unique_ptr<SERPRequest>&& request, double timeout, unsigned repetitions)
	{
		return std::vector<PendingResponse>();
	}
	
	std::vector<PendingResponse> SERPManager2::sendRequestMulti(const SERPRequest& request, double timeout, unsigned repetitions)
	{
		return std::vector<PendingResponse>();
	}
	
	void SERPManager2::registerPathForIncomingRequests(const std::string& path)
	{
	}
	
	void SERPManager2::removePathForIncomingRequests(const std::string & path)
	{
	}
	
	void SERPManager2::clearIncomingRequestPaths()
	{
	}
	
	bool SERPManager2::areIncomingRequests(const std::string & path) const
	{
		return false;
	}
	
	std::deque<std::unique_ptr<SERPRequest>> SERPManager2::getIncomingRequests(const std::string& path)
	{
		return std::deque<std::unique_ptr<SERPRequest>>();
	}
	
	void SERPManager2::sendResponse(std::unique_ptr<SERPResponse>&& response)
	{
	}
	
	void SERPManager2::sendResponse(const SERPResponse & response)
	{
	}
}