
#include "MiddlewarePipeline.hpp"
#include "ConcreteHandlers.hpp"

int main() {
   
    MiddlewarePipeline pipeline;

    pipeline.add(std::make_unique<LoggingHandler>())
            .add(std::make_unique<AuthHandler>())
		.add(std::make_unique<RateLimitHandler>())
        .add(std::make_unique<RouteHandler>());

    // ── Scenario 1: valid request to API ─────────────────────
    std::cout << "=== Request 1: valid GET /api/users ===\n";
	HttpRequest req1{ "GET", "/api/users", "valid_token" };
	pipeline.process(req1);

    // ── Scenario 2: missing auth token ───────────────────────
    std::cout << "\n=== Request 2: no auth token ===\n";
    HttpRequest r2{ "GET", "/api/data", "" };
    pipeline.process(r2);

    // ── Scenario 3: non-API path ──────────────────────────────
    std::cout << "\n=== Request 3: health check ===\n";
    HttpRequest r3{ "GET", "/health", "Bearer abc" };
    pipeline.process(r3);

    // ── Scenario 4: unknown route ─────────────────────────────
    std::cout << "\n=== Request 4: unknown route ===\n";
    HttpRequest r4{ "GET", "/unknown", "Bearer abc" };
    pipeline.process(r4);


    return 0;
}