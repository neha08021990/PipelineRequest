#include "MiddlewarePipeline.hpp"

MiddlewarePipeline& MiddlewarePipeline::add(std::unique_ptr<IHandler> handler) {

	if (!head_) {
		head_ = std::move(handler);
		tail_ = head_.get();
	}
	else
		tail_ = tail_->setNext(std::move(handler));
	return *this;
}

void MiddlewarePipeline::process(HttpRequest& req) {
	if (head_)
		head_->handleRequest(req);
}