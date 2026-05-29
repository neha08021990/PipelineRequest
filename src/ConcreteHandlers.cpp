#include "ConcreteHandlers.hpp"
void LoggingHandler::handleRequest(HttpRequest& req) {
	cout << "[LOG] " << req.method << " " << req.path << endl;
	req.isLogged = true;
	Handler::handleRequest(req);
}
void AuthHandler::handleRequest(HttpRequest& req) {
	if (req.authToken.empty()) {
		cout << "[AUTH] " << "No token — request rejected!" << endl;
		req.isValid = false;
		return;
	}
	req.isAuthenticated = true;
	cout << "[AUTH] Token Valid - authenticated " << endl;
	Handler::handleRequest(req);

}
void RateLimitHandler::handleRequest(HttpRequest& req) {
	if (req.path.substr(0, 5) == "/api/") {
		cout << "[RATE] API path — rate limited\n";
		req.isRateLimited = true;
	}
	else {
		cout << "[RATE] Non-API path — skipping\n";
	}
	Handler::handleRequest(req);
}

void RouteHandler::handleRequest(HttpRequest& req)  {
	if (!req.isValid) {
		cout << "[ROUTE] 403 Forbidden\n";
		return;
	}
	if (req.path == "/api/users" || req.path == "/api/data")
		cout << "[ROUTE] 200 OK — serving " << req.path << "\n";
	else if (req.path == "/health")
		cout << "[ROUTE] 200 OK — health check\n";
	else
		cout << "[ROUTE] 404 Not Found — " << req.path << "\n";
}