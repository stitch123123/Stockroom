#include <cstdlib>
#include <iostream>
#include "Api.h"
#include "Inventory.h"
#include "Server.h"
using namespace std;

int main(int argc, char* argv[]) {
    int port = 8080;
    if (argc > 1) {
        int requested = atoi(argv[1]);
        if (requested > 0 && requested < 65536) port = requested;
    }

    Inventory inventory("inventory.txt");
    Api api(inventory, "index.html");
    Server server(api, port);

    if (!server.run()) {
        cerr << "could not start the server on port " << port << endl;
        return 1;
    }
    return 0;
}
