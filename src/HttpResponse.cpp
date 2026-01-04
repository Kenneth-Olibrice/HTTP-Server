#include "HttpResponse.h"

void HttpResponse::parse(const std::string& raw) {
	std::stringstream stream(raw);

	// Read the start line information and store it in the appropriate member variables
	stream >> this->mHTTPVersion;
	std::string codeStr;
	stream >> codeStr;

	this->mStatusCode = std::stoi(codeStr);

	stream >> this->mReason;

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
		this->mBody += buffer;
	}
}	

std::string HttpResponse::serialize() {
	std::string responseStr;
	responseStr += (this->mHTTPVersion + " " + std::to_string(this->mStatusCode) + " " + this->mReason + "\r\n");
	
	for (auto it{ this->mHeaders.begin() }; it != this->mHeaders.end(); ++it) {
		responseStr += ((this->mHeaders[it->first] + ": " + this->mHeaders[it->second] + "\r\n"));
	}

	if (mHeaders.find("Content-Length") == mHeaders.end())
		responseStr += ("Content-Length: " + std::to_string(mBody.length()) + "\r\n");

	responseStr += "\r\n"; // Blank line between headers and body
	responseStr += this->mBody;

	return responseStr;
}