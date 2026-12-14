#ifndef INVENTORY_H
#define INVENTORY_H

#include <string>
#include <vector>
#include "HashTable.h"
#include "Product.h"
using namespace std;

struct CategoryInfo {
    string name;
    int count;
    double value;
};

struct Sale {
    int id;
    string date;
    string time;
    string productId;
    string productName;
    string category;
    bool laptop;
    int store;
    int quantity;
    double unitPrice;
    double unitCost;

    Sale() : id(0), laptop(false), store(0), quantity(0), unitPrice(0), unitCost(0) {}
    double revenue() const { return unitPrice * quantity; }
    double profit() const { return (unitPrice - unitCost) * quantity; }
};

struct Transfer {
    int id;
    string date;
    string time;
    string productId;
    string productName;
    int from;
    int to;
    int quantity;

    Transfer() : id(0), from(0), to(0), quantity(0) {}
};

struct Totals {
    double revenue;
    double profit;
    double laptopRevenue;
    int units;
    int laptops;
    int components;
    int transactions;

    Totals() : revenue(0), profit(0), laptopRevenue(0), units(0), laptops(0), components(0), transactions(0) {}

    void add(const Sale& sale) {
        revenue += sale.revenue();
        profit += sale.profit();
        units += sale.quantity;
        if (sale.laptop) {
            laptops += sale.quantity;
            laptopRevenue += sale.revenue();
        } else {
            components += sale.quantity;
        }
        transactions++;
    }
};

struct Row {
    string key;
    string name;
    string category;
    bool laptop;
    Totals totals;
    Row() : laptop(false) {}
};

struct Analytics {
    string month;
    string currentMonth;
    Totals totals;
    vector<Row> months;
    vector<Row> stores;
    vector<Row> categories;
    vector<Row> products;
};

struct Alert {
    string id;
    string name;
    int store;
    int quantity;
};

struct StoreSummary {
    int units;
    int stocked;
    int low;
    int out;
    double retailValue;
    double costValue;
    vector<CategoryInfo> categories;
    StoreSummary() : units(0), stocked(0), low(0), out(0), retailValue(0), costValue(0) {}
};

struct Summary {
    int productCount;
    StoreSummary stores[storeCount];
    vector<Alert> alerts;
    string currentMonth;
    size_t buckets;
    double loadFactor;
    size_t longestChain;
    size_t collisions;
};

class Inventory {
public:
    explicit Inventory(const string& dataFile);

    bool addProduct(const Product& input, string& error);
    bool updateProduct(const string& id, const Product& input, string& error);
    bool removeProduct(const string& id);
    bool adjustStock(const string& id, int store, int change, string& error);
    bool transferStock(const string& id, int from, int to, int quantity, string& error);
    bool recordSale(const string& id, int store, int quantity, double unitPrice, Sale& sale, string& error);
    const Product* findProduct(const string& id) const;

    vector<Product> listProducts(const string& search, const string& category, int store,
                                 const string& status, const string& sortBy, const string& order) const;
    vector<Sale> listSales(const string& from, const string& to, int store,
                           const string& productId, const string& search) const;
    static Totals totalsOf(const vector<Sale>& sales);
    const vector<Transfer>& transfers() const { return transferLog; }
    Analytics analytics(const string& month) const;
    Summary summary() const;

    vector<CategoryInfo> categoryInfo() const;
    bool addCategory(const string& name, string& error);
    bool renameCategory(const string& oldName, const string& newName, string& error);
    bool removeCategory(const string& name, string& error);

    bool saved() const { return saveOk; }

private:
    HashTable table;
    vector<string> categories;
    vector<Sale> sales;
    vector<Transfer> transferLog;
    string dataFile;
    bool saveOk;

    bool load();
    void seed();
    void seedSales();
    void save();
    int findCategory(const string& name) const;
    void sortCategories();
    bool checkCategoryName(const string& name, string& error) const;
    bool checkProduct(const Product& product, string& error) const;
};

#endif
