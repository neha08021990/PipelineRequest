#pragma once
#include <iostream>
#include <string>
using namespace std;

struct HttpRequest {
    std::string method;      // "GET", "POST", "DELETE"
    std::string path;        // "/api/users", "/health"
    std::string authToken;   // "Bearer xyz123" or ""
    bool        isValid = true;   // set false to stop chain
    bool        isLogged = false;
    bool        isAuthenticated = false;
    bool        isRateLimited = false;
};