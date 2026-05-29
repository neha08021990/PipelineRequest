#pragma once
#include "IHandler.hpp"

#include <memory>
class Handler : public IHandler {
	std::unique_ptr<IHandler> next_;
public:
	IHandler* setNext(std::unique_ptr<IHandler> next)override;

	void handleRequest(HttpRequest& request) override;
};