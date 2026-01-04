#pragma once
#include <string>
#include <optional>
#include <unordered_map>
#include <sstream>

class HttpMessage {
public:
	// Represents the different HTTP method types
	enum HttpMethod {
		GET,
		POST,
		PUT,
		DEL, // Cannot use DELETE as it is a reserved word in the Windows SDK TODO: Is this actually from the windows sdk or vanilla c++?
		HEAD,
		OPTIONS,
		PATCH,
		UNKNOWN
	};

	HttpMessage() = default; // Default initialization of all member variables is a valid state
	HttpMessage(std::string httpVersion, std::unordered_map<std::string, std::string> headers, std::string body, std::weak_ptr<bool> aliveFlag) : mHTTPVersion{ httpVersion }, mHeaders{ headers }, mBody{ body }, mClientShouldClose{ aliveFlag } {};
	
	// Class getters
	std::string getHTTPVersion() const { return this->mHTTPVersion; }
	std::optional<std::string> getHeaderValue(const std::string& headerName) const;
	std::string getBody() const { return this->mBody; }

	/*
	* This method for ensuring proper response routing is kind of cursed and I'll definitely change it later, but for now it works. The idea is that 
	* we can check the connectivity of the original client by seeing if the original shared_ptr has been destroyed (corresponding to the HttpSocket destructor being called)
	* and we can also check if any given HttpSocket is the one who sent the original request by checking if the shared ptrs refer to the same bool in memory (assuming the client is still connected).
	* Because a lot of copying and moving is being done, it is easier to have one shared ptr in the original thread and a bunch of weak ptrs to avoid refcount contention, although with a 
	* sufficiently carefully mapped out memory model, it may be possible to give each request a single shared ptr to the shouldClose bool and move it between threads without making any copies
	*/
	bool originalClientConnected() { return !(this->mClientShouldClose.expired()); }
	std::weak_ptr<bool> make_weak() { return this->mClientShouldClose; }

	// Static utility functions for converting between string and HttpMethod enum
	static HttpMethod stringToHttpMethod(const std::string& methodStr);
	static std::string httpMethodToString(const HttpMethod& method);

protected:
	std::weak_ptr<bool> mClientShouldClose;
	std::string mHTTPVersion;
	std::string mBody;
	std::unordered_map<std::string, std::string> mHeaders;
};