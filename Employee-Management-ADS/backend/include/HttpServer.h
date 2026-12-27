#ifndef ADS_HTTP_SERVER_H
#define ADS_HTTP_SERVER_H

#include <atomic>
#include <cctype>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include "Json.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using AdsSocket = SOCKET;
#define ADS_INVALID_SOCK INVALID_SOCKET
#define ADS_CLOSE_SOCK(s) closesocket(s)
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using AdsSocket = int;
#define ADS_INVALID_SOCK (-1)
#define ADS_CLOSE_SOCK(s) close(s)
#endif

namespace ads {

// Lightweight cross-platform HTTP/1.1 REST server library (header-only).
// Used solely for communication between the C++ engine and the HTML/JS frontend.
class HttpServer {
public:
    struct KV { std::string key; std::string value; };

    struct Request {
        std::string method;
        std::string path;
        std::string body;
        std::vector<KV> query;
        std::vector<KV> params;

        std::string getQuery(const std::string& k, const std::string& fb = "") const {
            for (const auto& kv : query) if (kv.key == k) return kv.value;
            return fb;
        }
        std::string getParam(const std::string& k, const std::string& fb = "") const {
            for (const auto& kv : params) if (kv.key == k) return kv.value;
            return fb;
        }
        bool parseJson(JsonValue& out, std::string& err) const {
            if (body.empty()) { out = JsonValue::object(); return true; }
            return JsonValue::tryParse(body, out, err);
        }
    };

    struct Response {
        int status = 200;
        std::string contentType = "application/json; charset=utf-8";
        std::string body;

        void setJson(const JsonValue& j, int code = 200) {
            status = code;
            contentType = "application/json; charset=utf-8";
            body = j.stringify();
        }
        void setOk(const JsonValue& data, int code = 200) {
            JsonValue o = JsonValue::object();
            o.set("ok", true);
            o.set("data", data);
            setJson(o, code);
        }
        void setError(const std::string& msg, int code = 400) {
            JsonValue o = JsonValue::object();
            o.set("ok", false);
            o.set("error", msg);
            setJson(o, code);
        }
    };

    using Handler = std::function<void(const Request&, Response&)>;

private:
    struct Route {
        std::string method;
        std::vector<std::string> segments;
        Handler handler;
    };

    std::vector<Route> routes_;
    std::string staticDir_;
    AdsSocket listenSock_ = ADS_INVALID_SOCK;
    std::atomic<bool> running_{false};

    static std::string toLower(std::string s) {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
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
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '+') out.push_back(' ');
            else if (s[i] == '%' && i + 2 < s.size()) {
                int v = 0;
                std::istringstream iss(s.substr(i + 1, 2));
                if (iss >> std::hex >> v) { out.push_back(static_cast<char>(v)); i += 2; }
                else out.push_back(s[i]);
            } else out.push_back(s[i]);
        }
        return out;
    }

    static std::vector<std::string> splitPath(const std::string& path) {
        std::vector<std::string> segs;
        std::string cur;
        for (char c : path) {
            if (c == '/') { if (!cur.empty()) { segs.push_back(cur); cur.clear(); } }
            else cur.push_back(c);
        }
        if (!cur.empty()) segs.push_back(cur);
        return segs;
    }

    static bool match(const Route& r, const Request& req, std::vector<KV>& params) {
        if (r.method != req.method) return false;
        auto segs = splitPath(req.path);
        if (r.segments.size() != segs.size()) return false;
        params.clear();
        for (size_t i = 0; i < segs.size(); ++i) {
            if (!r.segments[i].empty() && r.segments[i][0] == ':') {
                params.push_back({r.segments[i].substr(1), urlDecode(segs[i])});
            } else if (r.segments[i] != segs[i]) {
                return false;
            }
        }
        return true;
    }

    static std::string mime(const std::string& p) {
        auto ends = [&](const std::string& suf) {
            return p.size() >= suf.size() && toLower(p.substr(p.size() - suf.size())) == suf;
        };
        if (ends(".html")) return "text/html; charset=utf-8";
        if (ends(".css")) return "text/css; charset=utf-8";
        if (ends(".js")) return "application/javascript; charset=utf-8";
        if (ends(".json")) return "application/json; charset=utf-8";
        if (ends(".svg")) return "image/svg+xml";
        if (ends(".png")) return "image/png";
        return "application/octet-stream";
    }

    bool serveStatic(const std::string& path, Response& res) const {
        if (staticDir_.empty()) return false;
        std::string rel = (path.empty() || path == "/") ? "/index.html" : path;
        if (rel.find("..") != std::string::npos || rel.find('\\') != std::string::npos) return false;
        std::string full = staticDir_ + rel;
        std::ifstream ifs(full, std::ios::binary);
        if (!ifs.is_open()) return false;
        std::ostringstream oss;
        oss << ifs.rdbuf();
        res.status = 200;
        res.contentType = mime(full);
        res.body = oss.str();
        return true;
    }

    static const char* statusPhrase(int code) {
        switch (code) {
            case 200: return "OK";
            case 201: return "Created";
            case 204: return "No Content";
            case 400: return "Bad Request";
            case 404: return "Not Found";
            case 409: return "Conflict";
            case 500: return "Internal Server Error";
            default: return "OK";
        }
    }

    void handleClient(AdsSocket client) {
        std::string buf;
        char chunk[4096];
        size_t headEnd = std::string::npos;
        while (headEnd == std::string::npos) {
#ifdef _WIN32
            int n = recv(client, chunk, sizeof(chunk), 0);
#else
            ssize_t n = recv(client, chunk, sizeof(chunk), 0);
#endif
            if (n <= 0) { ADS_CLOSE_SOCK(client); return; }
            buf.append(chunk, static_cast<size_t>(n));
            headEnd = buf.find("\r\n\r\n");
            if (buf.size() > 8 * 1024 * 1024) { ADS_CLOSE_SOCK(client); return; }
        }

        Request req;
        std::istringstream hs(buf.substr(0, headEnd));
        std::string reqLine;
        std::getline(hs, reqLine);
        if (!reqLine.empty() && reqLine.back() == '\r') reqLine.pop_back();
        std::istringstream rl(reqLine);
        std::string rawTarget, ver;
        rl >> req.method >> rawTarget >> ver;

        size_t qpos = rawTarget.find('?');
        if (qpos == std::string::npos) req.path = urlDecode(rawTarget);
        else {
            req.path = urlDecode(rawTarget.substr(0, qpos));
            std::string qs = rawTarget.substr(qpos + 1);
            size_t st = 0;
            while (st < qs.size()) {
                size_t amp = qs.find('&', st);
                std::string pair = (amp == std::string::npos) ? qs.substr(st) : qs.substr(st, amp - st);
                size_t eq = pair.find('=');
                if (eq == std::string::npos) {
                    if (!pair.empty()) req.query.push_back({urlDecode(pair), ""});
                } else {
                    req.query.push_back({urlDecode(pair.substr(0, eq)), urlDecode(pair.substr(eq + 1))});
                }
                if (amp == std::string::npos) break;
                st = amp + 1;
            }
        }

        std::string line;
        size_t contentLen = 0;
        while (std::getline(hs, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            size_t col = line.find(':');
            if (col != std::string::npos && toLower(trim(line.substr(0, col))) == "content-length") {
                try { contentLen = static_cast<size_t>(std::stoul(trim(line.substr(col + 1)))); } catch (...) {}
            }
        }

        size_t bodyStart = headEnd + 4;
        if (contentLen > 8 * 1024 * 1024) contentLen = 0;
        while (buf.size() - bodyStart < contentLen) {
#ifdef _WIN32
            int n = recv(client, chunk, sizeof(chunk), 0);
#else
            ssize_t n = recv(client, chunk, sizeof(chunk), 0);
#endif
            if (n <= 0) break;
            buf.append(chunk, static_cast<size_t>(n));
        }
        if (contentLen > 0 && buf.size() >= bodyStart + contentLen) {
            req.body = buf.substr(bodyStart, contentLen);
        } else if (buf.size() > bodyStart) {
            req.body = buf.substr(bodyStart);
        }

        Response res;
        if (req.method == "OPTIONS") {
            res.status = 204;
            res.contentType = "text/plain";
        } else {
            bool matched = false;
            for (const auto& r : routes_) {
                std::vector<KV> params;
                if (match(r, req, params)) {
                    req.params = std::move(params);
                    try { r.handler(req, res); }
                    catch (const std::exception& ex) { res.setError(ex.what(), 500); }
                    matched = true;
                    break;
                }
            }
            if (!matched && !(req.method == "GET" && serveStatic(req.path, res))) {
                res.setError("Endpoint not found: " + req.method + " " + req.path, 404);
            }
        }

        std::ostringstream out;
        out << "HTTP/1.1 " << res.status << ' ' << statusPhrase(res.status) << "\r\n"
            << "Content-Type: " << res.contentType << "\r\n"
            << "Content-Length: " << res.body.size() << "\r\n"
            << "Access-Control-Allow-Origin: *\r\n"
            << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
            << "Access-Control-Allow-Headers: Content-Type\r\n"
            << "Connection: close\r\n\r\n"
            << res.body;

        std::string resp = out.str();
        size_t sent = 0;
        while (sent < resp.size()) {
#ifdef _WIN32
            int n = send(client, resp.data() + sent, static_cast<int>(resp.size() - sent), 0);
#else
            ssize_t n = send(client, resp.data() + sent, resp.size() - sent, 0);
#endif
            if (n <= 0) break;
            sent += static_cast<size_t>(n);
        }
        ADS_CLOSE_SOCK(client);
    }

public:
    ~HttpServer() { stop(); }
    void setStaticDir(const std::string& d) { staticDir_ = d; }
    void get(const std::string& p, Handler h) { routes_.push_back({"GET", splitPath(p), std::move(h)}); }
    void post(const std::string& p, Handler h) { routes_.push_back({"POST", splitPath(p), std::move(h)}); }
    void put(const std::string& p, Handler h) { routes_.push_back({"PUT", splitPath(p), std::move(h)}); }
    void del(const std::string& p, Handler h) { routes_.push_back({"DELETE", splitPath(p), std::move(h)}); }

    bool listen(const std::string& host, int port) {
#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
#endif
        listenSock_ = socket(AF_INET, SOCK_STREAM, 0);
        if (listenSock_ == ADS_INVALID_SOCK) return false;
        int opt = 1;
        setsockopt(listenSock_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(static_cast<uint16_t>(port));
        addr.sin_addr.s_addr = (host.empty() || host == "0.0.0.0") ? INADDR_ANY : inet_addr(host.c_str());

        if (bind(listenSock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 ||
            ::listen(listenSock_, 64) != 0) {
            ADS_CLOSE_SOCK(listenSock_);
            listenSock_ = ADS_INVALID_SOCK;
            return false;
        }

        running_ = true;
        std::cout << "=========================================================\n"
                  << " Balanced-Tree Employee & Record Index\n"
                  << " Server running at: http://localhost:" << port << "\n"
                  << "=========================================================\n"
                  << std::flush;

        while (running_) {
            sockaddr_in cli{};
#ifdef _WIN32
            int len = sizeof(cli);
#else
            socklen_t len = sizeof(cli);
#endif
            AdsSocket sock = accept(listenSock_, reinterpret_cast<sockaddr*>(&cli), &len);
            if (sock == ADS_INVALID_SOCK) { if (!running_) break; continue; }
            std::thread(&HttpServer::handleClient, this, sock).detach();
        }
#ifdef _WIN32
        WSACleanup();
#endif
        return true;
    }

    void stop() {
        running_ = false;
        if (listenSock_ != ADS_INVALID_SOCK) {
            ADS_CLOSE_SOCK(listenSock_);
            listenSock_ = ADS_INVALID_SOCK;
        }
    }
};

} // namespace ads

#endif // ADS_HTTP_SERVER_H
