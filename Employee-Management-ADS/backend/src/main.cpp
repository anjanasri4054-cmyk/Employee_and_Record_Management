#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include "../include/ApiServer.h"
#include "../include/EmployeeManager.h"

int main() {
    std::string frontendDir = "frontend";
    {
        std::ifstream f("frontend/index.html");
        if (!f.is_open()) {
            std::ifstream f2("../frontend/index.html");
            if (f2.is_open()) frontendDir = "../frontend";
            else frontendDir = "../../frontend";
        }
    }

    int port = 8080;
    if (const char* envPort = std::getenv("PORT")) {
        int p = std::atoi(envPort);
        if (p > 0 && p < 65536) port = p;
    }

    ads::EmployeeManager manager;
    ads::ApiServer server(manager, frontendDir);
    if (!server.start("0.0.0.0", port)) {
        std::cerr << "Failed to start server on port " << port << ".\n";
        return 1;
    }
    return 0;
}
