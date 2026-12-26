#include "SERP.h"
#include "Utility/Formatting.h"

#ifdef _WINDOWS
#include <WinSock2.h>
#endif // _WINDOWS
#ifdef _LINUX
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#endif // _LINUX
#include <cstring>

namespace SnackerEngine
{

	bool SERPHeader::getResponseFlag() const
	{
		return flags & 0b1000000000000000;
	}
	
	void SERPHeader::setResponseFlag(bool response)
	{
		if (response) {
			flags |= 0b1000000000000000;
		}
		else {
			flags &= 0b0111111111111111;
		}
	}

	bool SERPHeader::getLargeMessageFlag() const
	{
		return flags & 0b0100000000000000;
	}

	void SERPHeader::setLargeMessageFlag(bool isLargeMessage)
	{
		if (isLargeMessage) {
			flags |= 0b0100000000000000;
		}
		else {
			flags &= 0b1011111111111111;
		}
	}

	bool SERPHeader::getMultiSendFlag() const
	{
		return flags & 0b0010000000000000;
	}

	void SERPHeader::setMultiSendFlag(bool isMultiSend)
	{
		if (isMultiSend) {
			flags |= 0b0010000000000000;
		}
		else {
			flags &= 0b1101111111111111;
		}
	}

	bool SERPHeader::serialize(BufferView buffer) const
	{
		if (buffer.size() != serializedSize) return false;
		// Destination pointer
		std::byte* out = &buffer[0];
		// helper function for writing a 16bit integer into the buffer, converting from host to network byte order
		auto write16 = [&out](uint16_t value) {
			uint16_t netValue = htons(value);
			memcpy(out, &netValue, sizeof(netValue));
			out += sizeof(netValue);
			};
		// helper function for writing a 32bit integer into the buffer, converting from host to network byte order
		auto write32 = [&out](uint32_t value) {
			uint32_t netValue = htonl(value);
			memcpy(out, &netValue, sizeof(netValue));
			out += sizeof(netValue);
			};
		write16(source);
		write16(destination);
		write32(messageID);
		write32(contentLength);
		write16(flags);
		write16(statusCode);
		return true;
	}

	template<>
	std::string to_string(const SERPHeader& header)
	{
		return "source: " + to_string(header.source) + "\n" +
			"destination: " + to_string(header.destination) + "\n" +
			"messageID: " + to_string(header.messageID) + "\n" +
			"status code: " + to_string(header.statusCode);
	}

	std::optional<SERPHeader> SERPHeader::parse(ConstantBufferView buffer)
	{
		if (buffer.size() != serializedSize) return std::nullopt;
		// Source pointer
		const std::byte* in = &buffer[0];
		// helper function for reading a 16bit integer from the buffer, converting from network to host byte order
		auto read16 = [&in]() { 
			uint16_t value; 
			memcpy(&value, in, sizeof(value)); 
			in += sizeof(value); return ntohs(value);
			};
		auto read32 = [&in]() { 
			uint32_t value; 
			memcpy(&value, in, sizeof(value)); 
			in += sizeof(value); return ntohl(value);
			};
		SERPHeader result{};
		result.source = read16();
		if (result.source > 9999) return std::nullopt;
		result.destination = read16();
		if (result.destination> 9999) return std::nullopt;
		result.messageID = read32();
		result.contentLength = read32();
		result.flags = read16();
		result.statusCode = read16();
		return result;
	}

	std::unique_ptr<SERPMessage> SERPMessage::parse(const SERPHeader& header, ConstantBufferView buffer)
	{
		if (header.contentLength != buffer.size()) return nullptr;
		if (header.getResponseFlag()) {
			return SERPResponse::parse(header, buffer);
		}
		else {
			return SERPRequest::parse(header, buffer);
		}
	}

	bool SERPMessage::serializeDestinations(BufferView buffer) const
	{
		if (destinations.empty()) return true;
		if (buffer.size() != sizeof(uint16_t) * destinations.size()) return false;
		if (destinations.size() != header.destination) return false;
		std::size_t offset = 0;
		uint16_t temp;
		for (auto it = destinations.begin(); it != destinations.end(); ++it) {
			temp = *it;
			temp = htons(temp);
			memcpy(&buffer[offset], &temp, sizeof(uint16_t));
			offset += sizeof(uint16_t);
		}
		return true;
	}

	std::unordered_set<uint16_t> SERPMessage::parseDestinations(ConstantBufferView bufferView, std::uint16_t count)
	{
		if (bufferView.size() != count * sizeof(uint16_t)) return {};
		std::unordered_set<uint16_t> destinations;
		for (std::size_t i = 0; i < count; ++i) {
			std::uint16_t destination;
			memcpy(&destination, &bufferView[i * sizeof(uint16_t)], sizeof(uint16_t));
			if (destination > 9999) return {};
			destinations.insert(ntohs(destination));
		}
		return destinations;
	}

	SERPMessage::SERPMessage(const SERPMessage& other)
		: header(other.header), destinations(other.destinations) {}

	SERPMessage& SERPMessage::operator=(const SERPMessage& other)
	{
		this->header = other.header;
		this->destinations = other.destinations;
		return *this;
	}

	bool SERPMessage::isResponse() const
	{
		return header.getResponseFlag();
	}

	bool SERPMessage::isRequest() const
	{
		return !header.getResponseFlag();
	}

	void SERPMessage::addDestination(SERPID destination)
	{
		header.setMultiSendFlag(true);
		destinations.insert(destination);
		header.destination = static_cast<uint16_t>(destinations.size());
	}

	void SERPMessage::removeDestination(SERPID destination)
	{
		destinations.erase(destination);
		if (header.getMultiSendFlag())
			header.destination = static_cast<uint16_t>(destinations.size());
	}

	void SERPMessage::clearDestinations()
	{
		destinations.clear();
		if (header.getMultiSendFlag()) header.destination = 0;
	}

	void SERPRequest::finalize()
	{
		header.contentLength = static_cast<uint32_t>(sizeof(uint16_t) * destinations.size() + target.size() + 1 + content.size());
	}

	SERPRequest::SERPRequest(SERPHeader header, const std::string& target, ConstantBufferView content)
		: SERPMessage(header), target(target), content(content.copyBytes()) {}

	SERPRequest::SERPRequest(SERPHeader header, const std::string& target, ConstantBufferView content, std::unordered_set<uint16_t> destinations)
		: SERPMessage(header, std::move(destinations)), target(target), content(content.copyBytes()) {}

	std::unique_ptr<SERPRequest> SERPRequest::parse(const SERPHeader& header, ConstantBufferView buffer)
	{
		// Check if content has correct length
		if (header.contentLength != buffer.size()) return nullptr;
		// Check if multisend and parse destinations
		std::unordered_set<uint16_t> destinations{};
		if (header.getMultiSendFlag()) {
			if (buffer.size() < header.destination * sizeof(uint16_t)) return nullptr;
			destinations = std::move(parseDestinations(buffer.getBufferView(0, header.destination*sizeof(uint16_t)), header.destination));
			if (destinations.size() != header.destination) return nullptr;
			buffer = buffer.getBufferView(header.destination * sizeof(uint16_t));
		}
		// Find first newline to parse target string
		std::size_t newLinePos = buffer.find_first_of(static_cast<std::byte>('\n'));
		if (newLinePos == std::string::npos) return nullptr;
		// Return new message
		if (header.getMultiSendFlag()) {
			return std::unique_ptr<SERPRequest>(new SERPRequest(header, buffer.getBufferView(0, newLinePos).to_string(), buffer.getBufferView(newLinePos + 1), std::move(destinations)));
		}
		else {
			return std::unique_ptr<SERPRequest>(new SERPRequest(header, buffer.getBufferView(0, newLinePos).to_string(), buffer.getBufferView(newLinePos + 1)));
		}
	}

	Buffer SERPRequest::serialize()
	{
		Buffer result(SERPHeader::serializedSize + destinations.size() * sizeof(uint16_t) + target.size() + 1 + content.size());
		header.serialize(result.getBufferView(0, SERPHeader::serializedSize));
		std::size_t offset = SERPHeader::serializedSize;
		serializeDestinations(result.getBufferView(offset, destinations.size() * sizeof(uint16_t)));
		offset += destinations.size() * sizeof(uint16_t);
		if (!target.empty()) memcpy(&result[offset], &target[0], target.size());
		result.set(offset + target.size(), static_cast<std::byte>('\n'));
		offset += target.size() + 1;
		if (!content.empty()) memcpy(&result[offset], &content[0], content.size());
		return result;
	}

	std::vector<std::string> SERPRequest::splitTargetPath(const std::string& target)
	{
		if (target.empty()) return {};
		std::vector<std::string> result;
		std::size_t lastPos = target[0] == '/' ? 1 : 0;
		for (std::size_t i = lastPos; i < target.length(); ++i) {
			if (target[i] == '/') {
				result.push_back(target.substr(lastPos, i - lastPos));
				lastPos = i + 1;
			}
		}
		if (!target.ends_with('/')) {
			result.push_back(target.substr(lastPos));
		}
		return result;
	}

	SERPRequest::SERPRequest(const SERPRequest& other)
		: SERPMessage(other), target(other.target), content(other.content.copyBytes()) {}

	SERPRequest& SERPRequest::operator=(const SERPRequest& other)
	{
		SERPMessage::operator=(other);
		target = other.target;
		content = other.content.copyBytes();
		return *this;
	}

	SERPRequest::SERPRequest(SERPID destination, RequestStatusCode requestStatusCode, const std::string& target, const Buffer& content)
		: SERPMessage(SERPHeader{ 0, static_cast<uint16_t>(destination), 0, 0, 0b0000000000000000, static_cast<uint16_t>(requestStatusCode)}), target(target), content(content.copyBytes()) {}

	RequestStatusCode SERPRequest::getRequestStatusCode() const
	{
		return static_cast<RequestStatusCode>(header.statusCode);
	}

	template<>
	std::string to_string(const SERPRequest& request)
	{
		return to_string(request.getHeader()) + "\n" +
			"target: " + request.target + "\n" +
			"content: " + request.content.to_string();
	}

	void SERPResponse::finalize()
	{
		header.contentLength = static_cast<uint32_t>(sizeof(uint16_t) * destinations.size() + content.size());
	}

	SERPResponse::SERPResponse(SERPHeader header, ConstantBufferView content)
		: SERPMessage(header), content(content.copyBytes()) {}

	SERPResponse::SERPResponse(SERPHeader header, ConstantBufferView content, std::unordered_set<uint16_t> destinations)
		: SERPMessage(header, std::move(destinations)), content(content.copyBytes()) {}

	std::unique_ptr<SERPResponse> SERPResponse::parse(const SERPHeader& header, ConstantBufferView buffer)
	{
		// Check if content has correct length
		if (header.contentLength != buffer.size()) return nullptr;
		// Check if multisend and parse destinations
		if (header.getMultiSendFlag()) {
			if (buffer.size() < header.destination * sizeof(uint16_t)) return nullptr;
			std::unordered_set<uint16_t> destinations = std::move(parseDestinations(buffer.getBufferView(0, header.destination * sizeof(uint16_t)), header.destination));
			if (destinations.size() != header.destination) return nullptr;
			buffer = buffer.getBufferView(header.destination * sizeof(uint16_t));
			// Return new message
			return std::unique_ptr<SERPResponse>(new SERPResponse(header, buffer, std::move(destinations)));
		}
		else {
			// Return new message
			return std::unique_ptr<SERPResponse>(new SERPResponse(header, buffer));
		}
	}

	Buffer SERPResponse::serialize()
	{
		Buffer result(SERPHeader::serializedSize + destinations.size() * sizeof(uint16_t) + content.size());
		header.serialize(result.getBufferView(0, SERPHeader::serializedSize));
		std::size_t offset = SERPHeader::serializedSize;
		serializeDestinations(result.getBufferView(offset, destinations.size() * sizeof(uint16_t)));
		offset += destinations.size() * sizeof(uint16_t);
		if (!content.empty()) memcpy(&result[offset], &content[0], content.size());
		return result;
	}

	SERPResponse::SERPResponse(const SERPResponse& other)
		: SERPMessage(other), content(other.content.copyBytes()) {}

	SERPResponse& SERPResponse::operator=(const SERPResponse& other)
	{
		SERPMessage::operator=(other);
		content = other.content.copyBytes();
		return *this;
	}

	SERPResponse::SERPResponse(const SERPRequest& request, ResponseStatusCode responseStatusCode, const Buffer& content)
		: SERPMessage(SERPHeader{ 0, request.getHeader().source, request.getHeader().messageID, 0, 0b1000000000000000, static_cast<uint16_t>(responseStatusCode)}), content(content.copyBytes()) {}

	ResponseStatusCode SERPResponse::getResponseStatusCode() const
	{
		return static_cast<ResponseStatusCode>(header.statusCode);
	}

	template<>
	std::string to_string(const SERPResponse& response)
	{
		return to_string(response.getHeader()) + "\n" +
			"content: " + response.content.to_string();
	}

}