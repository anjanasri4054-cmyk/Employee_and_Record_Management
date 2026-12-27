#ifndef ADS_API_SERVER_H
#define ADS_API_SERVER_H

#include <string>
#include "EmployeeManager.h"
#include "HttpServer.h"

namespace ads {

// Registers all Project 18 REST endpoints on HttpServer and connects them to EmployeeManager.
class ApiServer {
private:
    EmployeeManager& manager_;
    HttpServer server_;
    void registerRoutes();

public:
    ApiServer(EmployeeManager& manager, const std::string& staticFrontendDir);
    bool start(const std::string& host, int port);
};

} // namespace ads

#endif // ADS_API_SERVER_H
