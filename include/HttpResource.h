#pragma once
#include <unordered_set>
#include <string>
#include<optional>
#include <string_view>


class HttpResource {
public:
	enum HttpResourceType {
		FILE,
		API
	};

	HttpResource(const std::string& URI);
	bool isWriteable() const { return this->mIsWriteable; };
	bool isReadable() const { return this->mIsReadable; };

private:
	bool mIsWriteable{ false };
	bool mIsReadable{ false };
	HttpResourceType mResourceType;
};

