#pragma once
#include "HttpMessage.h"

class HttpRequest : public HttpMessage {
public:
	HttpRequest() = default;
	explicit HttpRequest(const std::string& rawRequest);
	HttpRequest(const std::string& rawRequest, std::weak_ptr<bool> closeFlag);
	void parseRequest(const std::string& rawReqest);

	//// Class getters
	HttpMethod getMethod() const { return this->mMethod; }
	std::string getRequestTarget() const { return this->mRequestTarget; }
	std::string getRequestAuthority() const { return this->mRequestAuthority; };
	std::string getRequestPath() const { return this->mRequestPath; };

private:
	HttpMethod mMethod{ HttpMessage::UNKNOWN };
	std::string mRequestTarget{};
	std::string mRequestAuthority{};
	std::string mRequestPath{};
	std::shared_ptr<bool> mRecipientActive; // Points to the same value as the corresponding HttpSocket's mSHo
};



