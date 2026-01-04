#pragma once
#include "HttpMessage.h"

class HttpResponse : public HttpMessage {
public:
	HttpResponse() = default;
	explicit HttpResponse(const std::string& rawRequest);
	HttpResponse(int statusCode, std::string reason, std::string httpVersion,std::unordered_map<std::string,std::string>& headers,std::string body,std::weak_ptr<bool> aliveFlag) :
		HttpMessage(httpVersion,headers,body,aliveFlag),
		mStatusCode{statusCode},
		mReason{reason}
	{
	};

	void parse(const std::string& rawReqest);

	//// Class getters
	int getStatusCode() const { return this->mStatusCode; };
	std::string getReason() const { return this->mReason; };
	std::string serialize();

private:
	int mStatusCode{};
	std::string mReason;
};

