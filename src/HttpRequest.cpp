#include "HttpRequest.h"

HttpRequest::HttpRequest(const std::string& raw) {
	this->parseRequest(raw);
}

HttpRequest::HttpRequest(const std::string& raw, std::weak_ptr<bool> closeFlag) {
	mClientShouldClose = closeFlag; // TODO: Change inherited constructors around so this goes in the initializer list
	this->parseRequest(raw);
}

void HttpRequest::parseRequest(const std::string& raw) {
	std::stringstream stream(raw);

	// Read the start line information and store it in the appropriate member variables
	std::string requestMethodStr;
	stream >> requestMethodStr;
	this->mMethod = HttpMessage::stringToHttpMethod(requestMethodStr);

	stream >> this->mRequestTarget;
	stream >> this->mHTTPVersion;

	// Now read the request headers into the headers map
	std::string buffer;
	while (std::getline(stream, buffer)) {
		if (buffer.length() == 0)
			break; // End of headers

		std::string headerName = buffer.substr(0, buffer.find(":"));
		std::string headerValue = buffer.substr(buffer.find(":") + 2, buffer.length() - headerName.length() - 2 - 1);

		this->mHeaders[headerName] = headerValue;
	}

	// Finally, read the request body
	while (std::getline(stream, buffer)) {
		this->mBody += buffer + "\n";
	}
}