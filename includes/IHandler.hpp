#pragma once
#include "Helper.hpp"

class IHandler {
public:
	virtual void handleRequest(HttpRequest &request) = 0;
	virtual IHandler* setNext(std::unique_ptr<IHandler> next) = 0;
	virtual ~IHandler() = default;
};