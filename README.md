# PipelineRequest — HTTP Middleware Pipeline
### Chain of Responsibility + Builder Pattern — C++17
**Domain:** Web / Backend Systems (transferable to Automotive & Medical middleware)
**Patterns:** Chain of Responsibility · Builder · Template Method
**Track:** C++ System Design Learning — Milestone 2 Practice Project

---

## What This Project Demonstrates

A C++ implementation of an **HTTP request middleware pipeline** — the same architectural pattern used by Express.js, ASP.NET Core, and AUTOSAR BSW stacks.

Each incoming `HttpRequest` flows through a chain of handlers. Each handler decides if it should process the request, does its work, then passes it along. The `MiddlewarePipeline` (Builder) assembles the chain — `main()` never touches `setNext()` or `unique_ptr` ownership directly.

```
HttpRequest → LoggingHandler → AuthHandler → RateLimitHandler → RouteHandler
                                    ↓
                           (stops chain if no token)
```

---

## Project Structure

```
PipelineRequest/
├── includes/
│   ├── Helper.hpp              # HttpRequest struct
│   ├── IHandler.hpp            # Pure interface — handleRequest + setNext
│   ├── Handler.hpp             # Abstract base — next_ pointer + chain mechanics
│   ├── ConcreteHandlers.hpp    # 4 handler declarations
│   └── MiddlewarePipeline.hpp  # Builder — add() + process()
├── src/
│   ├── Handler.cpp             # setNext + default handleRequest
│   ├── ConcreteHandlers.cpp    # all 4 handler implementations
│   ├── MiddlewarePipeline.cpp  # add() links chain, process() calls head
│   └── main.cpp                # 4 request scenarios
├── tests/
│   └── test_pipeline.cpp       # doctest — unit + mock + fixture tests
├── ClassDiagram.bmp
├── SequenceDiagram.bmp
├── CMakeLists.txt
└── .gitignore
```

---

## Class Design

```
IHandler (interface)
│   + handleRequest(req&) = 0
│   + setNext(unique_ptr<IHandler>) = 0
│
└── Handler (abstract base)
    │   - next_ : unique_ptr<IHandler>
    │   + setNext() → stores next, returns IHandler*
    │   + handleRequest() → delegates to next_
    │
    ├── LoggingHandler    → logs method + path, sets isLogged
    ├── AuthHandler       → checks token, stops chain if empty
    ├── RateLimitHandler  → flags /api/ paths, sets isRateLimited
    └── RouteHandler      → returns 200 / 403 / 404

MiddlewarePipeline (Builder)
    - head_ : unique_ptr<IHandler>   ← first in chain
    - tail_ : IHandler*              ← last added, for linking
    + add(handler) → links via tail_->setNext(), returns *this
    + process(req) → calls head_->handleRequest(req)
```

### Diagrams
![Class Diagram](ClassDiagram.bmp)
![Sequence Diagram](SequenceDiagram.bmp)

---

## Handler Behaviour

| Handler | Condition | Action | Stops chain? |
|---|---|---|---|
| `LoggingHandler` | always | logs method + path, sets `isLogged = true` | never |
| `AuthHandler` | `authToken.empty()` | sets `isValid = false` | **YES** |
| `AuthHandler` | token present | sets `isAuthenticated = true` | no |
| `RateLimitHandler` | path starts with `/api/` | sets `isRateLimited = true` | never |
| `RouteHandler` | `!isValid` | prints 403 Forbidden | no |
| `RouteHandler` | known path | prints 200 OK | no |
| `RouteHandler` | unknown path | prints 404 Not Found | no |

---

## Key Design Decisions

### Why `IHandler` interface + `Handler` base class?

`IHandler` defines the **contract** — what every handler must do.
`Handler` adds the **chaining mechanics** — `next_` pointer and `setNext()`.
Concrete handlers only implement **business logic** — they never touch ownership.

```cpp
// Concrete handler only needs this:
void AuthHandler::handleRequest(HttpRequest& req) {
    if (req.authToken.empty()) {
        req.isValid = false;
        return;                       // intentional stop
    }
    req.isAuthenticated = true;
    Handler::handleRequest(req);      // pass to next
}
```

### Why `MiddlewarePipeline` (Builder)?

`main()` should never know about `setNext()` or `unique_ptr` linking.
The pipeline encapsulates all ownership. Fluent `.add().add()` interface
mirrors real frameworks (Express.js, ASP.NET Core).

```cpp
pipeline
    .add(std::make_unique<LoggingHandler>())
    .add(std::make_unique<AuthHandler>())
    .add(std::make_unique<RateLimitHandler>())
    .add(std::make_unique<RouteHandler>());
```

### Why `unique_ptr<IHandler>` throughout — not `unique_ptr<Handler>`?

`MiddlewarePipeline::add()` takes `unique_ptr<IHandler>`. For consistency,
`next_`, `setNext()` parameter, and return type all use `IHandler`.
Mixing `IHandler` and `Handler` in the same ownership chain causes a
type mismatch compile error.

### Chain always passes — except `AuthHandler`

Every handler calls `Handler::handleRequest(req)` at the end.
The only exception is `AuthHandler` which uses bare `return` when no token.
This is the **only legitimate reason** to break the chain.

---

## Build Instructions

### Prerequisites
- CMake 3.16+
- C++17 compiler (MSVC / GCC / Clang)
- [doctest](https://github.com/doctest/doctest) — download once to `D:/CppLibs/doctest/doctest.h`

### Build & Run

```powershell
cd PipelineRequest

# Generate build files (once)
cmake -S . -B build

# Compile
cmake --build build

# Run the application
.\out\build\x64-Debug\PipelineRequest.exe

# Run tests
.\out\build\x64-Debug\run_tests.exe
```

### Visual Studio
**File → Open → Folder** → select project root. VS detects `CMakeLists.txt` automatically.

---

## Expected Output

```
=== Request 1: valid GET /api/users ===
[LOG]   GET /api/users
[AUTH]  Token Valid - authenticated
[RATE]  API path — rate limited
[ROUTE] 200 OK — serving /api/users

=== Request 2: no auth token ===
[LOG]   GET /api/data
[AUTH]  No token — request rejected!
        ← chain stops here — RATE and ROUTE never called

=== Request 3: health check ===
[LOG]   GET /health
[AUTH]  Token Valid - authenticated
[RATE]  Non-API path — skipping
[ROUTE] 200 OK — health check

=== Request 4: unknown route ===
[LOG]   GET /unknown
[AUTH]  Token Valid - authenticated
[RATE]  Non-API path — skipping
[ROUTE] 404 Not Found — /unknown
```

---

## Test Strategy

Three test layers — each answers a different question:

| Layer | Uses | Verifies |
|---|---|---|
| **Unit — handler** | Real handler directly | Does each handler set correct flags? |
| **Unit — pipeline** | `MockHandler` (Test Spy) | Does pipeline call handlers? Does it stop when told? |
| **Integration** | `PipelineFixture` (real pipeline) | Does full chain produce correct end state? |

### Why MockHandler?

Real handlers print to console — doctest cannot check `cout` output.
`MockHandler` records calls so assertions are possible:

```cpp
CHECK(spy->callCount == 1);           // was it called?
CHECK(spy->lastRequest.path == "/health"); // with correct data?
CHECK(spy2->callCount == 0);          // was it correctly skipped?
```

### Why PipelineFixture?

Three integration tests all need the same pipeline setup.
`TEST_CASE_FIXTURE` gives each test a **fresh pipeline** automatically —
no shared state between tests.

### Test results
```
[doctest] test cases:  9 |  9 passed | 0 failed
[doctest] assertions: 18 | 18 passed | 0 failed
[doctest] Status: SUCCESS!
```

---

## Patterns Used

| Pattern | Where | Purpose |
|---|---|---|
| **Chain of Responsibility** | `Handler` + concrete handlers | Each handler processes and passes to next |
| **Builder** | `MiddlewarePipeline` | Assembles chain — hides ownership from `main()` |
| **Template Method** | `Handler::handleRequest()` | Base defines flow, derived classes override logic |
| **Test Spy** | `MockHandler` in tests | Records calls for unit test verification |

---

## Real World Connection

```
Express.js (Node.js)   app.use(logger).use(auth).use(router)
ASP.NET Core           app.UseLogging().UseAuth().UseRouting()
AUTOSAR BSW stack      COM → PDUR → IPDUM → FrIf
Medical device BSP     SensorDriver → Filter → Validator → Processor
```

The architecture is identical — only the domain changes.

---

## Known Improvements

| Issue | Status | Fix planned in |
|---|---|---|
| `using namespace std` in `Helper.hpp` | ⚠️ bad practice in headers | next refactor |
| `tail_` not explicitly initialized to `nullptr` | ⚠️ UB risk | next project |
| No return codes from handlers | ⏳ | next project |
| Synchronous chain only — no async pipeline | ⏳ | Milestone 3 |

---

## Learning Reference

- Roadmap: `cpp_learning_roadmap.md`
- CMake guide: `cmake_reference.html`
- doctest guide: `doctest_reference.html`
- PlantUML guide: `plantuml_reference.html`
- Code review checklist: `cpp_code_review_checklist.html`
