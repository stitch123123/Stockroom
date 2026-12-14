#ifndef SERVER_H
#define SERVER_H

#include "Api.h"
using namespace std;

class Server {
public:
    Server(Api& api, int port);
    bool run();

private:
    Api& api;
    int port;
};

#endif
