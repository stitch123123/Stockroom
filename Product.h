#ifndef PRODUCT_H
#define PRODUCT_H

#include <string>
using namespace std;

const int lowStockLimit = 3;
const int storeCount = 2;
const char* const storeNames[storeCount] = { "store 1", "store 2" };

inline string stockStatus(int quantity) {
    if (quantity == 0) return "out";
    if (quantity <= lowStockLimit) return "low";
    return "in";
}

struct Product {
    string id;
    string brand;
    string model;
    string category;
    double price;
    double cost;
    int stock[storeCount];

    Product() : price(0), cost(0) {
        stock[0] = 0;
        stock[1] = 0;
    }

    Product(const string& id, const string& brand, const string& model, const string& category,
            double price, double cost, int first, int second)
        : id(id), brand(brand), model(model), category(category), price(price), cost(cost) {
        stock[0] = first;
        stock[1] = second;
    }

    string name() const { return brand + " " + model; }
    int total() const { return stock[0] + stock[1]; }
    double value() const { return price * total(); }
    double costValue() const { return cost * total(); }
    bool laptop() const { return category == "Laptops"; }
    string status() const { return stockStatus(total()); }
};

#endif
