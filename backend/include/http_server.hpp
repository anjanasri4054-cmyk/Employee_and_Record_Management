#ifndef HTTP_SERVER_HPP
#define HTTP_SERVER_HPP

#include <atomic>
#include <cctype>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include "dynamic_array.hpp"
#include "json.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketType = SOCKET;
#define INVALID_SOCK INVALID_SOCKET
#define CLOSE_SOCK(s) closesocket(s)
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketType = int;
#define INVALID_SOCK (-1)
#define CLOSE_SOCK(s) close(s)
#endif

// Lightweight self-contained HTTP/1.1 REST server library (header-only).
// Supports CORS, path params (:id), query strings, JSON helpers, and static file serving.
class HttpServer {
public:
    struct KeyValue {
        std::string key;
        std::string value;
        KeyValue() {}
        KeyValue(const std::string& k, const std::string& v) : key(k), value(v) {}
    };

    struct Request {
        std::string method;
        std::string rawTarget;
        std::string path;
        std::string body;
        DynamicArray<KeyValue> headers;
        DynamicArray<KeyValue> query;
        DynamicArray<KeyValue> params;

        std::string getQuery(const std::string& key, const std::string& fallback = "") const {
            for (size_t i = 0; i < query.size(); ++i)
                if (query[i].key == key) return query[i].value;
            return fallback;
        }

        std::string getParam(const std::string& key, const std::string& fallback = "") const {
            for (size_t i = 0; i < params.size(); ++i)
                if (params[i].key == key) return params[i].value;
            return fallback;
        }

        std::string getHeader(const std::string& key, const std::string& fallback = "") const {
            std::string lowerKey = toLower(key);
            for (size_t i = 0; i < headers.size(); ++i)
                if (toLower(headers[i].key) == lowerKey) return headers[i].value;
            return fallback;
        }

        bool parseJson(JsonValue& out, std::string& error) const {
            if (body.empty()) {
                out = JsonValue::object();
                return true;
            }
            return JsonValue::tryParse(body, out, error);
        }
    };

    struct Response {
        int status = 200;
        std::string contentType = "application/json; charset=utf-8";
        std::string body;
        DynamicArray<KeyValue> extraHeaders;

        void setJson(const JsonValue& j, int code = 200) {
            status = code;
            contentType = "application/json; charset=utf-8";
            body = j.stringify();
        }

        void setError(const std::string& message, int code = 400) {
            JsonValue obj = JsonValue::object();
            obj.set("ok", false);
            obj.set("error", message);
            setJson(obj, code);
        }

        void setOk(const JsonValue& data, int code = 200) {
            JsonValue obj = JsonValue::object();
            obj.set("ok", true);
            obj.set("data", data);
            setJson(obj, code);
        }

        void setHeader(const std::string& k, const std::string& v) {
            extraHeaders.pushBack(KeyValue(k, v));
        }
    };

    using Handler = std::function<void(const Request&, Response&)>;

private:
    struct Route {
        std::string method;
        std::string pattern;
        DynamicArray<std::string> segments;
        Handler handler;
    };

    DynamicArray<Route> routes_;
    std::string staticDir_;
    SocketType listenSocket_ = INVALID_SOCK;
    std::atomic<bool> running_{false};

    static std::string toLower(const std::string& s) {
        std::string out = s;
        for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return out;
    }

    static std::string trim(const std::string& s) {
        size_t a = 0;
        while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
        size_t b = s.size();
        while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
        return s.substr(a, b - a);
    }

    static std::string urlDecode(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '+') {
                out.push_back(' ');
            } else if (s[i] == '%' && i + 2 < s.size()) {
                int val = 0;
                std::istringstream iss(s.substr(i + 1, 2));
                if (iss >> std::hex >> val) {
                    out.push_back(static_cast<char>(val));
                    i += 2;
                } else {
                    out.push_back(s[i]);
                }
            } else {
                out.push_back(s[i]);
            }
        }
        return out;
    }

    static DynamicArray<std::string> splitPath(const std::string& path) {
        DynamicArray<std::string> segs;
        std::string cur;
        for (char c : path) {
            if (c == '/') {
                if (!cur.empty()) { segs.pushBack(cur); cur.clear(); }
            } else {
                cur.push_back(c);
            }
        }
        if (!cur.empty()) segs.pushBack(cur);
        return segs;
    }

    static bool matchRoute(const Route& r, const Request& req, DynamicArray<KeyValue>& outParams) {
        if (r.method != req.method) return false;
        DynamicArray<std::string> reqSegs = splitPath(req.path);
        if (r.segments.size() != reqSegs.size()) return false;
        outParams.clear();
        for (size_t i = 0; i < r.segments.size(); ++i) {
            if (!r.segments[i].empty() && r.segments[i][0] == ':') {
                outParams.pushBack(KeyValue(r.segments[i].substr(1), urlDecode(reqSegs[i])));
            } else if (r.segments[i] != reqSegs[i]) {
                return false;
            }
        }
        return true;
    }

    static std::string statusText(int code) {
        switch (code) {
            case 200: return "OK";
            case 201: return "Created";
            case 204: return "No Content";
            case 400: return "Bad Request";
            case 404: return "Not Found";
            case 405: return "Method Not Allowed";
            case 409: return "Conflict";
            case 500: return "Internal Server Error";
            default: return "OK";
        }
    }

    static std::string mimeType(const std::string& path) {
        auto endsWith = [](const std::string& str, const std::string& suffix) {
            if (str.size() < suffix.size()) return false;
            return toLower(str.substr(str.size() - suffix.size())) == toLower(suffix);
        };
        if (endsWith(path, ".html") || endsWith(path, ".htm")) return "text/html; charset=utf-8";
        if (endsWith(path, ".css")) return "text/css; charset=utf-8";
        if (endsWith(path, ".js")) return "application/javascript; charset=utf-8";
        if (endsWith(path, ".json")) return "application/json; charset=utf-8";
        if (endsWith(path, ".svg")) return "image/svg+xml";
        if (endsWith(path, ".png")) return "image/png";
        if (endsWith(path, ".jpg") || endsWith(path, ".jpeg")) return "image/jpeg";
        if (endsWith(path, ".ico")) return "image/x-icon";
        if (endsWith(path, ".csv")) return "text/csv; charset=utf-8";
        return "application/octet-stream";
    }

    bool tryServeStatic(const std::string& reqPath, Response& res) const {
        if (staticDir_.empty()) return false;
        std::string safePath = reqPath;
        if (safePath == "/" || safePath.empty()) safePath = "/index.html";
        if (safePath.find("..") != std::string::npos) return false;
        if (safePath.find('\\') != std::string::npos) return false;

        std::string fullPath = staticDir_;
        if (!fullPath.empty() && (fullPath.back() == '/' || fullPath.back() == '\\')) {
            fullPath.pop_back();
        }
        fullPath += safePath;

        std::ifstream ifs(fullPath, std::ios::binary);
        if (!ifs.is_open()) return false;
        std::ostringstream oss;
        oss << ifs.rdbuf();
        res.status = 200;
        res.contentType = mimeType(fullPath);
        res.body = oss.str();
        return true;
    }

    static bool sendAll(SocketType sock, const char* data, size_t len) {
        size_t sent = 0;
        while (sent < len) {
#ifdef _WIN32
            int n = send(sock, data + sent, static_cast<int>(len - sent), 0);
#else
            ssize_t n = send(sock, data + sent, len - sent, 0);
#endif
            if (n <= 0) return false;
            sent += static_cast<size_t>(n);
        }
        return true;
    }

    void handleClient(SocketType client) {
        std::string buffer;
        buffer.reserve(4096);
        char chunk[4096];

        // Read until headers end
        size_t headerEnd = std::string::npos;
        while (headerEnd == std::string::npos) {
#ifdef _WIN32
            int n = recv(client, chunk, sizeof(chunk), 0);
#else
            ssize_t n = recv(client, chunk, sizeof(chunk), 0);
#endif
            if (n <= 0) { CLOSE_SOCK(client); return; }
            buffer.append(chunk, static_cast<size_t>(n));
            headerEnd = buffer.find("\r\n\r\n");
            if (buffer.size() > 1024 * 1024 * 8) { CLOSE_SOCK(client); return; }
        }

        Request req;
        std::istringstream headerStream(buffer.substr(0, headerEnd));
        std::string requestLine;
        if (!std::getline(headerStream, requestLine)) { CLOSE_SOCK(client); return; }
        if (!requestLine.empty() && requestLine.back() == '\r') requestLine.pop_back();

        std::istringstream rl(requestLine);
        std::string version;
        rl >> req.method >> req.rawTarget >> version;

        // Split path & query
        size_t qpos = req.rawTarget.find('?');
        if (qpos == std::string::npos) {
            req.path = urlDecode(req.rawTarget);
        } else {
            req.path = urlDecode(req.rawTarget.substr(0, qpos));
            std::string qs = req.rawTarget.substr(qpos + 1);
            size_t start = 0;
            while (start < qs.size()) {
                size_t amp = qs.find('&', start);
                std::string pair = (amp == std::string::npos) ? qs.substr(start) : qs.substr(start, amp - start);
                size_t eq = pair.find('=');
                if (eq == std::string::npos) {
                    if (!pair.empty()) req.query.pushBack(KeyValue(urlDecode(pair), ""));
                } else {
                    req.query.pushBack(KeyValue(urlDecode(pair.substr(0, eq)), urlDecode(pair.substr(eq + 1))));
                }
                if (amp == std::string::npos) break;
                start = amp + 1;
            }
        }

        // Parse headers
        std::string line;
        size_t contentLength = 0;
        while (std::getline(headerStream, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string k = trim(line.substr(0, colon));
                std::string v = trim(line.substr(colon + 1));
                req.headers.pushBack(KeyValue(k, v));
                if (toLower(k) == "content-length") {
                    try { contentLength = static_cast<size_t>(std::stoul(v)); } catch (...) { contentLength = 0; }
                }
            }
        }

        // Read remaining body
        size_t bodyStart = headerEnd + 4;
        if (contentLength > 1024 * 1024 * 8) contentLength = 0;
        while (buffer.size() - bodyStart < contentLength) {
#ifdef _WIN32
            int n = recv(client, chunk, sizeof(chunk), 0);
#else
            ssize_t n = recv(client, chunk, sizeof(chunk), 0);
#endif
            if (n <= 0) break;
            buffer.append(chunk, static_cast<size_t>(n));
        }
        if (contentLength > 0 && buffer.size() >= bodyStart + contentLength) {
            req.body = buffer.substr(bodyStart, contentLength);
        } else if (buffer.size() > bodyStart) {
            req.body = buffer.substr(bodyStart);
        }

        Response res;
        if (req.method == "OPTIONS") {
            res.status = 204;
            res.contentType = "text/plain";
        } else {
            bool matched = false;
            for (size_t i = 0; i < routes_.size(); ++i) {
                DynamicArray<KeyValue> params;
                if (matchRoute(routes_[i], req, params)) {
                    req.params = params;
                    try {
                        routes_[i].handler(req, res);
                    } catch (const std::exception& ex) {
                        res.setError(std::string("Server error: ") + ex.what(), 500);
                    } catch (...) {
                        res.setError("Unexpected server error", 500);
                    }
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                if (req.method == "GET" && tryServeStatic(req.path, res)) {
                    // Static file served
                } else {
                    res.setError("Endpoint not found: " + req.method + " " + req.path, 404);
                }
            }
        }

        std::ostringstream out;
        out << "HTTP/1.1 " << res.status << ' ' << statusText(res.status) << "\r\n"
            << "Content-Type: " << res.contentType << "\r\n"
            << "Content-Length: " << res.body.size() << "\r\n"
            << "Access-Control-Allow-Origin: *\r\n"
            << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
            << "Access-Control-Allow-Headers: Content-Type, Authorization\r\n"
            << "Connection: close\r\n";
        for (size_t i = 0; i < res.extraHeaders.size(); ++i) {
            out << res.extraHeaders[i].key << ": " << res.extraHeaders[i].value << "\r\n";
        }
        out << "\r\n" << res.body;

        std::string rawResp = out.str();
        sendAll(client, rawResp.data(), rawResp.size());
        CLOSE_SOCK(client);
    }

public:
    HttpServer() = default;
    ~HttpServer() { stop(); }

    void setStaticDir(const std::string& dir) { staticDir_ = dir; }

    void addRoute(const std::string& method, const std::string& pattern, Handler handler) {
        Route r;
        r.method = method;
        r.pattern = pattern;
        r.segments = splitPath(pattern);
        r.handler = std::move(handler);
        routes_.pushBack(std::move(r));
    }

    void get(const std::string& pattern, Handler h) { addRoute("GET", pattern, std::move(h)); }
    void post(const std::string& pattern, Handler h) { addRoute("POST", pattern, std::move(h)); }
    void put(const std::string& pattern, Handler h) { addRoute("PUT", pattern, std::move(h)); }
    void del(const std::string& pattern, Handler h) { addRoute("DELETE", pattern, std::move(h)); }

    bool listen(const std::string& host, int port) {
#ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            std::cerr << "WSAStartup failed.\n";
            return false;
        }
#endif
        listenSocket_ = socket(AF_INET, SOCK_STREAM, 0);
        if (listenSocket_ == INVALID_SOCK) {
            std::cerr << "Failed to create socket.\n";
            return false;
        }

        int opt = 1;
        setsockopt(listenSocket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(static_cast<uint16_t>(port));
        addr.sin_addr.s_addr = (host == "0.0.0.0" || host.empty()) ? INADDR_ANY : inet_addr(host.c_str());

        if (bind(listenSocket_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
            std::cerr << "Failed to bind port " << port << ".\n";
            CLOSE_SOCK(listenSocket_);
            listenSocket_ = INVALID_SOCK;
            return false;
        }

        if (::listen(listenSocket_, 64) != 0) {
            std::cerr << "Failed to listen on port " << port << ".\n";
            CLOSE_SOCK(listenSocket_);
            listenSocket_ = INVALID_SOCK;
            return false;
        }

        running_ = true;
        std::cout << "========================================================\n";
        std::cout << " Employee Index System Backend Server running!\n";
        std::cout << " API & Web Dashboard: http://localhost:" << port << "\n";
        std::cout << " Press Ctrl+C to stop.\n";
        std::cout << "========================================================\n";
        std::cout.flush();

        while (running_) {
            sockaddr_in clientAddr{};
#ifdef _WIN32
            int clientLen = sizeof(clientAddr);
#else
            socklen_t clientLen = sizeof(clientAddr);
#endif
            SocketType client = accept(listenSocket_, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
            if (client == INVALID_SOCK) {
                if (!running_) break;
                continue;
            }
            // Handle sequentially on worker threads? Detached threads give concurrent handling
            // while main app guards state with a mutex.
            std::thread(&HttpServer::handleClient, this, client).detach();
        }

#ifdef _WIN32
        WSACleanup();
#endif
        return true;
    }

    void stop() {
        running_ = false;
        if (listenSocket_ != INVALID_SOCK) {
            CLOSE_SOCK(listenSocket_);
            listenSocket_ = INVALID_SOCK;
        }
    }
};

#endif // HTTP_SERVER_HPP
