#include "Server.h"

#include <cstring>
#include <iostream>
#include <sstream>
#include "Text.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
typedef SOCKET SocketHandle;
const SocketHandle badSocket = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int SocketHandle;
const SocketHandle badSocket = -1;
#endif

using namespace std;

namespace {

const size_t maxHeaderSize = 16384;
const size_t maxBodySize = 65536;

void closeSocket(SocketHandle handle) {
#ifdef _WIN32
    closesocket(handle);
#else
    close(handle);
#endif
}

void limitWaiting(SocketHandle handle) {
#ifdef _WIN32
    DWORD milliseconds = 5000;
    setsockopt(handle, SOL_SOCKET, SO_RCVTIMEO, (const char*)&milliseconds, sizeof(milliseconds));
#else
    timeval limit;
    limit.tv_sec = 5;
    limit.tv_usec = 0;
    setsockopt(handle, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
#endif
}

string statusText(int status) {
    switch (status) {
        case 200: return "OK";
        case 201: return "Created";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        default: return "Internal Server Error";
    }
}

bool readRequest(SocketHandle client, Request& request) {
    string data;
    char buffer[4096];
    size_t headerEnd = string::npos;

    while (headerEnd == string::npos) {
        int received = recv(client, buffer, (int)sizeof(buffer), 0);
        if (received <= 0) return false;
        data.append(buffer, received);
        headerEnd = data.find("\r\n\r\n");
        if (headerEnd == string::npos && data.size() > maxHeaderSize) return false;
    }

    string head = data.substr(0, headerEnd);
    string body = data.substr(headerEnd + 4);

    istringstream lines(head);
    string line;
    getline(lines, line);
    istringstream first(line);
    string target;
    string version;
    first >> request.method >> target >> version;
    if (request.method.empty() || target.empty()) return false;

    while (getline(lines, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        size_t colon = line.find(':');
        if (colon == string::npos) continue;
        request.headers[toLowerText(trimText(line.substr(0, colon)))] = trimText(line.substr(colon + 1));
    }

    size_t length = 0;
    map<string, string>::const_iterator lengthHeader = request.headers.find("content-length");
    if (lengthHeader != request.headers.end()) {
        long parsed = atol(lengthHeader->second.c_str());
        if (parsed < 0 || (size_t)parsed > maxBodySize) return false;
        length = (size_t)parsed;
    }

    while (body.size() < length) {
        int received = recv(client, buffer, (int)sizeof(buffer), 0);
        if (received <= 0) return false;
        body.append(buffer, received);
    }
    body.resize(length);

    size_t question = target.find('?');
    if (question == string::npos) {
        request.path = target;
    } else {
        request.path = target.substr(0, question);
        request.query = parseForm(target.substr(question + 1));
    }
    request.form = parseForm(body);
    return true;
}

void sendResponse(SocketHandle client, const Response& response) {
    ostringstream out;
    out << "HTTP/1.1 " << response.status << " " << statusText(response.status) << "\r\n"
        << "Content-Type: " << response.type << (response.type == "application/json" ? "; charset=utf-8" : "") << "\r\n"
        << "Content-Length: " << response.body.size() << "\r\n"
        << "Cache-Control: no-store\r\n"
        << "X-Content-Type-Options: nosniff\r\n"
        << "Connection: close\r\n\r\n"
        << response.body;

    string data = out.str();
    size_t sent = 0;
    while (sent < data.size()) {
        int count = send(client, data.c_str() + sent, (int)(data.size() - sent), 0);
        if (count <= 0) return;
        sent += (size_t)count;
    }
}

}

Server::Server(Api& api, int port) : api(api), port(port) {}

bool Server::run() {
#ifdef _WIN32
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
#else
    signal(SIGPIPE, SIG_IGN);
#endif

    SocketHandle listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == badSocket) return false;

#ifndef _WIN32
    int reuse = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif

    sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons((unsigned short)port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(listener, (sockaddr*)&address, sizeof(address)) != 0 || listen(listener, 16) != 0) {
        closeSocket(listener);
        return false;
    }

    cout << "inventory is running at http://localhost:" << port << endl;

    while (true) {
        SocketHandle client = accept(listener, 0, 0);
        if (client == badSocket) continue;
        limitWaiting(client);

        Request request;
        if (readRequest(client, request)) {
            Response response = api.handle(request);
            sendResponse(client, response);
        } else {
            Response response;
            response.status = 400;
            response.body = "{\"error\":\"bad request\"}";
            sendResponse(client, response);
        }
        closeSocket(client);
    }
    return true;
}
