#pragma once
#include "Handler.hpp"

class LoggingHandler : public Handler {
public:
	void handleRequest(HttpRequest& req)override;
};

class AuthHandler : public Handler {
public:
	void handleRequest(HttpRequest& req)override;
};

class RateLimitHandler : public Handler {
public:
	void handleRequest(HttpRequest& req)override;
};
class RouteHandler : public Handler {
public:
	void handleRequest(HttpRequest& req) override;
};
