#include "HttpMessage.h"

std::optional<std::string> HttpMessage::getHeaderValue(const std::string& headerName) const {
	auto it{ mHeaders.find(headerName) };
	if (it != mHeaders.end()) {
		return it->second;
	}
	return std::nullopt;
}

HttpMessage::HttpMethod HttpMessage::stringToHttpMethod(const std::string& methodStr) {
	if (methodStr == "GET") return HttpMethod::GET;
	if (methodStr == "POST") return HttpMethod::POST;
	if (methodStr == "PUT") return HttpMethod::PUT;
	if (methodStr == "DELETE") return HttpMethod::DEL;
	if (methodStr == "HEAD") return HttpMethod::HEAD;
	if (methodStr == "OPTIONS") return HttpMethod::OPTIONS;
	if (methodStr == "PATCH") return HttpMethod::PATCH;
	return HttpMethod::UNKNOWN;
}

std::string HttpMessage::httpMethodToString(const HttpMethod& method) {
	switch (method) {
	case HttpMethod::GET:
		return "GET";
		break;
	case HttpMethod::POST:
		return "POST";
		break;
	case HttpMethod::PUT:
		return "PUT";
		break;
	case HttpMethod::DEL:
		return "DELETE";
		break;
	case HttpMethod::HEAD:
		return "HEAD";
		break;
	case HttpMethod::OPTIONS:
		return "OPTIONS";
		break;
	case HttpMethod::PATCH:
		return "PATCH";
		break;
	default:
		return "UNKNOWN";
		break;
	}
}
