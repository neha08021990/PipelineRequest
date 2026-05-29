#pragma once
#include "Handler.hpp"

class MiddlewarePipeline {
	std::unique_ptr<IHandler> head_;
	IHandler* tail_;
public:
	MiddlewarePipeline& add(std::unique_ptr<IHandler> handler);
	void process(HttpRequest& req);
};