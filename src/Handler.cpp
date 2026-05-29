
#include "Handler.hpp"
IHandler* Handler::setNext(std::unique_ptr<IHandler> next) {
	next_ = std::move(next);
	return next_.get();
}

void Handler::handleRequest(HttpRequest& request) {
	if (next_) {
		next_->handleRequest(request);
	}
}