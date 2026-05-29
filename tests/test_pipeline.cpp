#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include "MiddlewarePipeline.hpp"
#include "Handler.hpp" 
#include "ConcreteHandlers.hpp"


// ════════════════════════════════════════════════════════════
// MOCK HANDLER — for testing Pipeline in isolation
// ════════════════════════════════════════════════════════════
class MockHandler : public IHandler {
public:
    int         callCount = 0;
    HttpRequest lastRequest;
    bool        shouldStop = false;  // simulate AuthHandler stopping chain

    IHandler* setNext(std::unique_ptr<IHandler> next) override {
        next_ = std::move(next);
        return next_.get();
    }

    void handleRequest(HttpRequest& req) override {
        callCount++;
        lastRequest = req;
        if (!shouldStop && next_)
            next_->handleRequest(req);
    }

private:
    std::unique_ptr<IHandler> next_;
};
// ════════════════════════════════════════════════════════════
// FIXTURE — shared setup for Pipeline tests
// ════════════════════════════════════════════════════════════
struct PipelineFixture {
    MiddlewarePipeline pipeline;

    PipelineFixture() {
        // Real pipeline — built once, used by all fixture tests
        pipeline
            .add(std::make_unique<LoggingHandler>())
            .add(std::make_unique<AuthHandler>())
            .add(std::make_unique<RateLimitHandler>())
            .add(std::make_unique<RouteHandler>());
    }
};


// ════════════════════════════════════════════════════════════
// SECTION 1 — Individual handler tests (no mock needed)
// ════════════════════════════════════════════════════════════

TEST_CASE("LoggingHandler sets isLogged flag") {
    LoggingHandler handler;
    HttpRequest req{ "GET", "/api/users", "Bearer xyz" };

    handler.handleRequest(req);

    CHECK(req.isLogged == true);
}

TEST_CASE("AuthHandler — token logic") {
    SUBCASE("valid token — sets isAuthenticated") {
        AuthHandler handler;
        HttpRequest req{ "GET", "/api/users", "Bearer xyz" };
        handler.handleRequest(req);

        CHECK(req.isAuthenticated == true);
        CHECK(req.isValid == true);
    }

    SUBCASE("empty token — sets isValid false, stops chain") {
        AuthHandler handler;
        HttpRequest req{ "GET", "/api/users", "" };
        handler.handleRequest(req);

        CHECK(req.isAuthenticated == false);
        CHECK(req.isValid == false);
    }
}

TEST_CASE("RateLimitHandler — path logic") {
    SUBCASE("API path — sets isRateLimited") {
        RateLimitHandler handler;
        HttpRequest req{ "GET", "/api/users", "Bearer xyz" };
        handler.handleRequest(req);

        CHECK(req.isRateLimited == true);
    }

    SUBCASE("non-API path — does not set isRateLimited") {
        RateLimitHandler handler;
        HttpRequest req{ "GET", "/health", "Bearer xyz" };
        handler.handleRequest(req);

        CHECK(req.isRateLimited == false);
    }
}

// ════════════════════════════════════════════════════════════
// SECTION 2 — Pipeline tests using MockHandler
// ════════════════════════════════════════════════════════════

TEST_CASE("Pipeline calls first handler") {
    auto mock = std::make_unique<MockHandler>();
    MockHandler* spy = mock.get();  // keep raw ptr to inspect later

    MiddlewarePipeline pipeline;
    pipeline.add(std::move(mock));

    HttpRequest req{ "GET", "/health", "Bearer xyz" };
    pipeline.process(req);

    CHECK(spy->callCount == 1);
    CHECK(spy->lastRequest.path == "/health");
}

TEST_CASE("Pipeline passes request through all handlers") {
    auto mock1 = std::make_unique<MockHandler>();
    auto mock2 = std::make_unique<MockHandler>();
    auto mock3 = std::make_unique<MockHandler>();

    MockHandler* spy1 = mock1.get();
    MockHandler* spy2 = mock2.get();
    MockHandler* spy3 = mock3.get();

    MiddlewarePipeline pipeline;
    pipeline
        .add(std::move(mock1))
        .add(std::move(mock2))
        .add(std::move(mock3));

    HttpRequest req{ "GET", "/health", "Bearer xyz" };
    pipeline.process(req);

    // All three handlers must have been called
    CHECK(spy1->callCount == 1);
    CHECK(spy2->callCount == 1);
    CHECK(spy3->callCount == 1);
}

TEST_CASE("Pipeline stops when handler sets isValid false") {
    auto mock1 = std::make_unique<MockHandler>();
    auto mock2 = std::make_unique<MockHandler>();

    MockHandler* spy1 = mock1.get();
    MockHandler* spy2 = mock2.get();

    // First handler stops the chain
    spy1->shouldStop = true;

    MiddlewarePipeline pipeline;
    pipeline
        .add(std::move(mock1))
        .add(std::move(mock2));

    HttpRequest req{ "GET", "/api/data", "" };
    pipeline.process(req);

    CHECK(spy1->callCount == 1);  // first handler ran
    CHECK(spy2->callCount == 0);  // second never called
}

// ════════════════════════════════════════════════════════════
// SECTION 3 — Full integration tests using fixture
// ════════════════════════════════════════════════════════════

TEST_CASE_FIXTURE(PipelineFixture, "valid API request — all handlers run") {
    HttpRequest req{ "GET", "/api/users", "Bearer xyz" };
    pipeline.process(req);

    CHECK(req.isLogged == true);
    CHECK(req.isAuthenticated == true);
    CHECK(req.isRateLimited == true);
    CHECK(req.isValid == true);
}

TEST_CASE_FIXTURE(PipelineFixture, "no token — chain stops at AuthHandler") {
    HttpRequest req{ "GET", "/api/data", "" };
    pipeline.process(req);

    CHECK(req.isLogged == true);   // LoggingHandler ran
    CHECK(req.isAuthenticated == false);  // AuthHandler blocked it
    CHECK(req.isRateLimited == false);  // RateLimitHandler never ran
    CHECK(req.isValid == false);  // marked invalid
}

TEST_CASE_FIXTURE(PipelineFixture, "non-API path — rate limit skipped") {
    HttpRequest req{ "GET", "/health", "Bearer xyz" };
    pipeline.process(req);

    CHECK(req.isLogged == true);
    CHECK(req.isAuthenticated == true);
    CHECK(req.isRateLimited == false);  // /health is not /api/
    CHECK(req.isValid == true);
}