#ifndef API_H
#define API_H

#include <map>
#include <string>
#include <vector>
#include "Inventory.h"
using namespace std;

struct Request {
    string method;
    string path;
    map<string, string> query;
    map<string, string> form;
    map<string, string> headers;
};

struct Response {
    int status;
    string type;
    string body;
    Response() : status(200), type("application/json") {}
};

class Api {
public:
    Api(Inventory& inventory, const string& pageFile);
    Response handle(const Request& request);

private:
    Inventory& inventory;
    string pageFile;

    Response page() const;
    Response finish(const Response& response) const;

    Response listProducts(const Request& request) const;
    Response getProduct(const string& id) const;
    Response createProduct(const Request& request);
    Response updateProduct(const string& id, const Request& request);
    Response deleteProduct(const string& id);
    Response changeStock(const string& id, const Request& request);
    Response transfer(const Request& request);
    Response listTransfers() const;
    Response sell(const Request& request);
    Response listSales(const Request& request) const;
    Response stats() const;
    Response analytics(const Request& request) const;

    Response listCategories() const;
    Response createCategory(const Request& request);
    Response renameCategory(const string& name, const Request& request);
    Response deleteCategory(const string& name);
};

#endif
