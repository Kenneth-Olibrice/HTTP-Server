// HttpServer.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <WinSock2.h>
#include <WS2tcpip.h>
#include <Windows.h>
#include <string>
#include <sstream>
#include "HttpRequest.h"
#include "HttpResponse.h"
#include "HttpListener.h"
#include "HttpSocket.h"
#include <vector>
#include <iterator>
#include <optional>
#include <thread>
#include <mutex>
#include<queue>
#include "ThreadsafeQueue.h"
#include <fstream>
#include <filesystem>
#include <unordered_set>
#include <boost/json.hpp>
#include <memory>

#pragma comment(lib,"Ws2_32.lib")

using Path = std::filesystem::path;

typedef struct HttpResource {
	enum HttpResourceType {
		HTTP_FILE,
		HTTP_API
	};
	bool mWriteAllowed{ false };
	bool mReadAllowed{ false };
	HttpResourceType mResourceType{};
} HttpResource;

typedef struct ServerConfigs {
	std::string mPort{ "8080" };
	int mInitialClientNum{ 500 };
	int mMaxClientNum{ 1000 };
	WSAData mWinsockInfo; // Intentionally uninitialized. Gets set only if the program state is valid (without winsock there is no server)
	std::string mRoot;

} ServerConfigs;

static const std::string CURRENT_DIRECTORY{ std::filesystem::absolute(std::filesystem::current_path()).string() };
static std::string CONFIG_DIR{ ".." }; // TODO: Change in production to cwd ""
ServerConfigs gConfigs;
static std::unordered_map<std::string, HttpResource> gPermittedResources;

// Returns true if a file startup was successful and false if it was not and the currently loaded settings are default
void startupFromFile() noexcept {
	using namespace boost::json;
	std::ifstream startupReader{ CONFIG_DIR + "/server_configs.json" };

	std::string line;
	std::string readFile;
	while (std::getline(startupReader, line)) {
		readFile += line;
	}

	object top{ parse(readFile).as_object() };

	// Load admin-configured paths targets for HTTP requests
	auto paths{ top.find("paths") };
	if (paths != top.end()) {
		object pathsObj{ paths->value().as_object()};
		for (auto it{ pathsObj.begin() }; it != pathsObj.end(); ++it) {
			object current = it->value().as_object();
			gPermittedResources[it->key()] =
				HttpResource{ current["writeable"].as_bool(),current["readable"].as_bool(),static_cast<HttpResource::HttpResourceType>(current["type"].as_int64()) };
		}
	}
	
	auto port{ top.find("port") };
	if (port != top.end()) {
		gConfigs.mPort = port->value().as_string();
	}
	
	auto initialClientsNum{ top.find("initial-clients") };
	if (initialClientsNum != top.end()) {
		gConfigs.mInitialClientNum = initialClientsNum->value().as_int64();
	}

	auto maxClientsNum{ top.find("max-clients") };
	if (maxClientsNum != top.end()) {
		gConfigs.mMaxClientNum = maxClientsNum->value().as_int64();
	}
	

	auto root{ top.find("root") };
	if (root != top.end()) {
		gConfigs.mRoot = root->value().as_string();
	}
	else {
		gConfigs.mRoot = std::filesystem::absolute(Path{ ".." }).string(); // TODO: for prod return this to the CWD, but for debugging it's set this way
	}

	std::cout << "Successfully started with configs read from server_configs.json\n";
}

int main()
{
	// Load server configs if they exist
	startupFromFile();

	int iResult = WSAStartup(MAKEWORD(2, 2), &gConfigs.mWinsockInfo);
	if (iResult != 0) {
		std::cerr << "Failed to initialize Winsock\n";
		return 1;
	}


	// WINSOCK SETUP
	struct addrinfo* result = NULL;
	struct addrinfo hints;
	ZeroMemory(&hints, sizeof(hints));

	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;
	hints.ai_flags = AI_PASSIVE;

	iResult = getaddrinfo(NULL, gConfigs.mPort.c_str(), &hints, &result);
	if (iResult != 0) {
		std::cerr << "Could not find socket at port " << gConfigs.mPort << ". Exiting.\n";
		WSACleanup();
		return 1;
	}
	// END OF WINSOCK SETUP


	ThreadsafeQueue<HttpRequest> requests;
	ThreadsafeQueue<HttpResponse> responses;

	std::mutex clientsMutex;
	std::vector<HttpSocket> clients;
	clients.reserve(gConfigs.mInitialClientNum); // Preallocate space for clients to avoid reallocation during operation
	std::cout << "Listening on port " << gConfigs.mPort << "...\n";

	// Accept new client connections
	std::thread acceptThread([&clients, &result, &clientsMutex](int maxClients) {
		HttpListener listener{ result };
		freeaddrinfo(result);

		while (true) {
			std::optional<HttpSocket> potentialClient{ listener.acceptConnection() };
			if (potentialClient.has_value()) {
				const std::lock_guard<std::mutex> clientsLock(clientsMutex);
				// Reject all clients beyond a certain threshold
				if (clients.size() >= maxClients)
					continue;

				clients.push_back(std::move(potentialClient.value()));
				std::cout << "Accepted new client connection. Total clients: " << clients.size() << "\n";
			}
		}
	},gConfigs.mMaxClientNum);

	std::thread processRequestThread([&requests, &responses]() {
		try {
			while (true) {
				// No requests to serve, come back later
				if (requests.empty())
					continue;

				HttpRequest request{ requests.pop() };

				std::string responseBody;
				std::string line;

				Path requestedPath{ gConfigs.mRoot + request.getRequestTarget() };
				requestedPath = requestedPath.lexically_normal();

				//std::cout << requestedPath << "\n";
				auto foundIt{ gPermittedResources.find(requestedPath.string()) }; // Iterator in our resources map
				if (foundIt == gPermittedResources.end()) {
					std::unordered_map<std::string, std::string> t{};
					HttpResponse failureResponse{ 404,"Not Found","HTTP/1.1",t,responseBody,request.make_weak() };
					responses.push(failureResponse);
					continue;
				}

				if (foundIt->second.mReadAllowed == false) {
					std::unordered_map<std::string, std::string> t{};
					HttpResponse failureResponse{ 405,"Method Not Allowed","HTTP/1.1",t,"",request.make_weak() };
					responses.push(failureResponse);
					continue;
				}

				std::ifstream resourceReader{ requestedPath.string() };
				if (!resourceReader.is_open()) {
					std::unordered_map<std::string, std::string> t{};
					HttpResponse failureResponse{ 404,"Not Found","HTTP/1.1",t,responseBody,request.make_weak() };
					responses.push(failureResponse);
					continue;
				}

				HttpResponse* response;
				std::unordered_map<std::string, std::string> responseHeaders{};

				switch (request.getMethod()) {
					case HttpMessage::GET:
						while (std::getline(resourceReader, line)) {
							responseBody += line;
						}

						response = new HttpResponse(200, "OK", "HTTP/1.1", responseHeaders, responseBody, request.make_weak());
						responses.push(*response);
						delete response;
						resourceReader.close();
						break;
					case HttpMessage::HEAD:
						response = new HttpResponse(200, "OK", "HTTP/1.1", responseHeaders, "", request.make_weak());
						responses.push(*response);
						delete response;
						resourceReader.close();
						break;
					default:
						response = new HttpResponse(501, "Not Implemneted", "HTTP/1.1", responseHeaders, "", request.make_weak());
						responses.push(*response);
						delete response;
						resourceReader.close();
						break;
				}
			}
		}
		catch (...) {
			std::cerr << "Request handling thread threw an excpetion\n";
			std::terminate();
		}
		});

	acceptThread.detach();
	//processRequestThread.detach();

	// TODO: Examine whether the try-catch block would be better fitted inside some of the other threads as opposed to main
	try {
		do {
			const std::lock_guard<std::mutex> clientsLock(clientsMutex);

			// Iterate through clients and service all requests
			for (auto it{ clients.begin() }; it != clients.end(); /* To avoid issues with iterator invalidation, do nothing here*/) {
				// Check if the client has disconnected
				if(it->shouldClose()) {
					it = clients.erase(it);
					continue;
				}

				// Read the client's request
				std::optional<std::string> request{ it->getRequest() };

				// If the async io read the request, queue it up for the worker threads
				if (request.has_value()) {
					// Construct an HttpRequest object from the raw request string
					HttpRequest httpRequest{ request.value(), it->make_weak() };

					// Add request to request queue
					requests.push(httpRequest);
					std::cout << httpRequest.getBody();
				}
				++it;
			}

			// No responses to return
			if (responses.empty())
				continue;

			HttpResponse possibleResponse{ responses.pop() };
			// A temporary solution to ensure each response is properly routed by taking an advantage of how shared ptrs work to see if
			if (possibleResponse.originalClientConnected())
				for (auto it{ clients.begin() }; it != clients.end(); ++it) {
					std::shared_ptr<bool> clientClosePtr{ possibleResponse.make_weak().lock() };
					if (clientClosePtr == it->make_weak().lock()) {
						it->sendResponse(possibleResponse.serialize());
					}
				}
		} while (true);
	}
	catch (...) {
		std::cerr << "Fatal error. Last WSA error reported: " << WSAGetLastError() << "\n";
		WSACleanup();
		return 1;
	}

	// Final program cleanup. No need to free resource since all of our objects are RAII compliant
	WSACleanup();
	return 0;
}
