#include "httplib.h"
#include "json.hpp"
#include <iostream>

int main()
{
    httplib::Server svr;
    svr.Get("/hello", [](const httplib::Request &, httplib::Response &res)
            {
        nlohmann::json j = {{"message", "Lexora Suite is working!"}};
        res.set_content(j.dump(), "application/json"); });
    std::cout << "Server running at http://localhost:8080\n";
    svr.listen("localhost", 8080);
}