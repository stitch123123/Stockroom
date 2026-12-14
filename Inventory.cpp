#include "Inventory.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <map>
#include "Sorting.h"
#include "Text.h"
using namespace std;

namespace {

bool validId(const string& id) {
    if (id.size() < 2 || id.size() > 12) return false;
    for (size_t i = 0; i < id.size(); i++) {
        unsigned char c = (unsigned char)id[i];
        if (!isalnum(c) && c != '-' && c != '_') return false;
    }
    return true;
}

bool categoryBefore(const string& a, const string& b) {
    return toLowerText(a) < toLowerText(b);
}

vector<string> splitTabs(const string& line) {
    vector<string> parts;
    size_t start = 0;
    while (true) {
        size_t end = line.find('\t', start);
        if (end == string::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, end - start));
        start = end + 1;
    }
    return parts;
}

double roundToCents(double value) {
    return floor(value * 100.0 + 0.5) / 100.0;
}

bool idBefore(const Product& a, const Product& b) {
    return a.id < b.id;
}

void clockNow(string& date, string& hours) {
    time_t now = time(0);
    tm* parts = localtime(&now);
    char d[16];
    char h[16];
    strftime(d, sizeof(d), "%Y-%m-%d", parts);
    strftime(h, sizeof(h), "%H:%M:%S", parts);
    date = d;
    hours = h;
}

string thisMonth() {
    time_t now = time(0);
    char buffer[16];
    strftime(buffer, sizeof(buffer), "%Y-%m", localtime(&now));
    return buffer;
}

bool saleNewer(const Sale& a, const Sale& b) {
    return a.id > b.id;
}

bool saleOlder(const Sale& a, const Sale& b) {
    return (a.date + " " + a.time) < (b.date + " " + b.time);
}

bool rowBefore(const Row& a, const Row& b) {
    if (a.totals.units != b.totals.units) return a.totals.units > b.totals.units;
    if (a.totals.revenue != b.totals.revenue) return a.totals.revenue > b.totals.revenue;
    return a.name < b.name;
}

bool categoryRowBefore(const Row& a, const Row& b) {
    return a.totals.revenue > b.totals.revenue;
}

bool alertBefore(const Alert& a, const Alert& b) {
    return a.quantity < b.quantity;
}

}

Inventory::Inventory(const string& dataFile) : dataFile(dataFile), saveOk(true) {
    if (!load()) {
        categories.clear();
        sales.clear();
        transferLog.clear();
        table.clear();
        seed();
        seedSales();
        save();
    }
}

bool Inventory::load() {
    ifstream in(dataFile.c_str());
    if (!in) return false;

    string line;
    getline(in, line);
    if (line != "V\t2") {
        in.close();
        string backup = dataFile + ".old";
        remove(backup.c_str());
        rename(dataFile.c_str(), backup.c_str());
        return false;
    }

    while (getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        vector<string> p = splitTabs(line);

        if (p.size() == 2 && p[0] == "C") {
            if (!p[1].empty() && findCategory(p[1]) < 0) categories.push_back(p[1]);
        } else if (p.size() == 9 && p[0] == "P") {
            Product product(p[1], p[2], p[3], p[4], strtod(p[5].c_str(), 0), strtod(p[6].c_str(), 0),
                            atoi(p[7].c_str()), atoi(p[8].c_str()));
            if (validId(product.id) && !product.brand.empty() && product.price > 0 &&
                product.stock[0] >= 0 && product.stock[1] >= 0) {
                if (findCategory(product.category) < 0) categories.push_back(product.category);
                table.insert(product);
            }
        } else if (p.size() == 12 && p[0] == "S") {
            Sale s;
            s.id = atoi(p[1].c_str());
            s.date = p[2];
            s.time = p[3];
            s.productId = p[4];
            s.productName = p[5];
            s.category = p[6];
            s.laptop = p[7] == "1";
            s.store = atoi(p[8].c_str());
            s.quantity = atoi(p[9].c_str());
            s.unitPrice = strtod(p[10].c_str(), 0);
            s.unitCost = strtod(p[11].c_str(), 0);
            if (s.store >= 0 && s.store < storeCount && s.quantity > 0) sales.push_back(s);
        } else if (p.size() == 9 && p[0] == "T") {
            Transfer t;
            t.id = atoi(p[1].c_str());
            t.date = p[2];
            t.time = p[3];
            t.productId = p[4];
            t.productName = p[5];
            t.from = atoi(p[6].c_str());
            t.to = atoi(p[7].c_str());
            t.quantity = atoi(p[8].c_str());
            transferLog.push_back(t);
        }
    }
    sortCategories();
    return true;
}

void Inventory::seed() {
    const char* names[] = { "Laptops", "Graphics cards", "Processors", "Memory", "Storage",
                            "Motherboards", "Power supplies", "Cooling" };
    for (int i = 0; i < 8; i++) categories.push_back(names[i]);
    sortCategories();

    table.insert(Product("LAP-001", "Lenovo", "ThinkPad E14 Gen 6", "Laptops", 849, 710, 8, 5));
    table.insert(Product("LAP-002", "Lenovo", "LOQ 15", "Laptops", 999, 840, 6, 4));
    table.insert(Product("LAP-003", "HP", "ProBook 450 G10", "Laptops", 779, 650, 7, 3));
    table.insert(Product("LAP-004", "HP", "Victus 15", "Laptops", 729, 610, 9, 6));
    table.insert(Product("LAP-005", "Dell", "Latitude 5450", "Laptops", 1099, 930, 4, 6));
    table.insert(Product("LAP-006", "Dell", "Inspiron 15 3530", "Laptops", 649, 540, 10, 8));
    table.insert(Product("LAP-007", "ASUS", "TUF Gaming A15", "Laptops", 899, 760, 5, 2));
    table.insert(Product("LAP-008", "ASUS", "VivoBook 15", "Laptops", 579, 480, 12, 9));
    table.insert(Product("LAP-009", "Acer", "Aspire 5", "Laptops", 549, 455, 11, 0));
    table.insert(Product("LAP-010", "Apple", "MacBook Air M3", "Laptops", 1099, 960, 3, 5));
    table.insert(Product("GPU-001", "NVIDIA", "GeForce RTX 4060", "Graphics cards", 299, 255, 6, 4));
    table.insert(Product("GPU-002", "NVIDIA", "GeForce RTX 4070", "Graphics cards", 589, 505, 2, 3));
    table.insert(Product("CPU-001", "AMD", "Ryzen 5 7600", "Processors", 209, 172, 9, 7));
    table.insert(Product("CPU-002", "AMD", "Ryzen 7 7800X3D", "Processors", 399, 345, 3, 1));
    table.insert(Product("CPU-003", "Intel", "Core i5-14400F", "Processors", 189, 155, 8, 6));
    table.insert(Product("CPU-004", "Intel", "Core i7-14700K", "Processors", 399, 342, 4, 0));
    table.insert(Product("RAM-001", "Corsair", "Vengeance DDR5 32GB", "Memory", 119, 94, 14, 10));
    table.insert(Product("RAM-002", "Kingston", "Fury Beast DDR5 16GB", "Memory", 64, 49, 20, 15));
    table.insert(Product("SSD-001", "Samsung", "990 EVO 1TB NVMe SSD", "Storage", 99, 78, 16, 11));
    table.insert(Product("SSD-002", "WD", "Blue SN580 1TB SSD", "Storage", 79, 62, 13, 9));
    table.insert(Product("MB-001", "ASUS", "PRIME B650M-A Motherboard", "Motherboards", 149, 122, 7, 5));
    table.insert(Product("MB-002", "MSI", "MAG B760 Tomahawk Motherboard", "Motherboards", 189, 158, 4, 6));
    table.insert(Product("PSU-001", "Corsair", "RM750e Power Supply", "Power supplies", 109, 88, 9, 6));
    table.insert(Product("COOL-001", "DeepCool", "AK400 CPU Cooler", "Cooling", 34, 24, 18, 12));
}

void Inventory::seedSales() {
    vector<Product> all = table.getAllProducts();
    mergeSort(all, idBefore);
    vector<Product> pool;
    for (size_t i = 0; i < all.size(); i++) {
        pool.push_back(all[i]);
        if (all[i].laptop()) pool.push_back(all[i]);
    }

    unsigned state = 2024;
    auto next = [&state](unsigned limit) -> unsigned {
        state = state * 1103515245u + 12345u;
        return (state >> 16) % limit;
    };

    time_t now = time(0);
    tm today = *localtime(&now);
    vector<Sale> made;

    for (int back = 5; back >= 0; back--) {
        tm first = today;
        first.tm_mon -= back;
        first.tm_mday = 1;
        first.tm_hour = 12;
        first.tm_isdst = -1;
        mktime(&first);

        int lastDay;
        if (back == 0) {
            lastDay = today.tm_mday - 1;
        } else {
            tm end = first;
            end.tm_mon += 1;
            end.tm_mday = 0;
            mktime(&end);
            lastDay = end.tm_mday;
        }
        if (lastDay < 1) continue;

        int count = 12 + (5 - back) * 3 + (int)next(6);
        if (back == 0) count = count * lastDay / 28 + 1;

        for (int i = 0; i < count; i++) {
            unsigned pick = next((unsigned)pool.size());
            const Product& p = pool[pick];
            Sale s;
            s.productId = p.id;
            s.productName = p.name();
            s.category = p.category;
            s.laptop = p.laptop();
            unsigned storeRoll = next(100);
            unsigned quantityRoll = p.laptop() ? next(5) : next(3);
            unsigned priceRoll = next(9);
            s.store = storeRoll < 55 ? 0 : 1;
            s.quantity = p.laptop() ? (quantityRoll == 0 ? 2 : 1) : 1 + (int)quantityRoll;
            s.unitPrice = floor(p.price * (96 + priceRoll) / 100.0 + 0.5);
            s.unitCost = p.cost;

            int day = 1 + (int)next((unsigned)lastDay);
            int hour = 9 + (int)next(10);
            int minute = (int)next(60);
            int second = (int)next(60);
            char date[48];
            char hours[48];
            snprintf(date, sizeof(date), "%04d-%02d-%02d", first.tm_year + 1900, first.tm_mon + 1, day);
            snprintf(hours, sizeof(hours), "%02d:%02d:%02d", hour, minute, second);
            s.date = date;
            s.time = hours;
            made.push_back(s);
        }
    }

    mergeSort(made, saleOlder);
    for (size_t i = 0; i < made.size(); i++) made[i].id = (int)i + 1;
    sales = made;
}

void Inventory::save() {
    ofstream out(dataFile.c_str(), ios::trunc);
    if (!out) {
        saveOk = false;
        return;
    }

    out << "V\t2\n";
    for (size_t i = 0; i < categories.size(); i++) out << "C\t" << categories[i] << "\n";

    vector<Product> all = table.getAllProducts();
    mergeSort(all, idBefore);
    out << fixed << setprecision(2);
    for (size_t i = 0; i < all.size(); i++) {
        const Product& p = all[i];
        out << "P\t" << p.id << "\t" << p.brand << "\t" << p.model << "\t" << p.category << "\t"
            << p.price << "\t" << p.cost << "\t" << p.stock[0] << "\t" << p.stock[1] << "\n";
    }
    for (size_t i = 0; i < sales.size(); i++) {
        const Sale& s = sales[i];
        out << "S\t" << s.id << "\t" << s.date << "\t" << s.time << "\t" << s.productId << "\t"
            << s.productName << "\t" << s.category << "\t" << (s.laptop ? 1 : 0) << "\t" << s.store << "\t"
            << s.quantity << "\t" << s.unitPrice << "\t" << s.unitCost << "\n";
    }
    for (size_t i = 0; i < transferLog.size(); i++) {
        const Transfer& t = transferLog[i];
        out << "T\t" << t.id << "\t" << t.date << "\t" << t.time << "\t" << t.productId << "\t"
            << t.productName << "\t" << t.from << "\t" << t.to << "\t" << t.quantity << "\n";
    }
    out.flush();
    saveOk = out.good();
}

int Inventory::findCategory(const string& name) const {
    string wanted = toLowerText(trimText(name));
    for (size_t i = 0; i < categories.size(); i++) {
        if (toLowerText(categories[i]) == wanted) return (int)i;
    }
    return -1;
}

void Inventory::sortCategories() {
    sort(categories.begin(), categories.end(), categoryBefore);
}

bool Inventory::checkCategoryName(const string& name, string& error) const {
    if (name.empty()) {
        error = "category name is required";
        return false;
    }
    if (name.size() > 20) {
        error = "category name can have at most 20 characters";
        return false;
    }
    return true;
}

bool Inventory::checkProduct(const Product& p, string& error) const {
    if (p.brand.empty()) {
        error = "brand is required";
        return false;
    }
    if (p.brand.size() > 24) {
        error = "brand can have at most 24 characters";
        return false;
    }
    if (p.model.empty()) {
        error = "model is required";
        return false;
    }
    if (p.model.size() > 40) {
        error = "model can have at most 40 characters";
        return false;
    }
    if (findCategory(p.category) < 0) {
        error = "choose an existing category";
        return false;
    }
    if (!(p.price > 0) || p.price > 1000000) {
        error = "price must be greater than zero and at most 1,000,000";
        return false;
    }
    if (!(p.cost > 0) || p.cost > 1000000) {
        error = "purchase cost must be greater than zero and at most 1,000,000";
        return false;
    }
    for (int i = 0; i < storeCount; i++) {
        if (p.stock[i] < 0) {
            error = string(storeNames[i]) + " quantity cannot be negative";
            return false;
        }
        if (p.stock[i] > 1000000) {
            error = string(storeNames[i]) + " quantity cannot be more than 1,000,000";
            return false;
        }
    }
    return true;
}

bool Inventory::addProduct(const Product& input, string& error) {
    Product p = input;
    p.id = toUpperText(trimText(input.id));
    p.brand = cleanText(input.brand);
    p.model = cleanText(input.model);
    p.category = cleanText(input.category);

    if (!validId(p.id)) {
        error = "id must be 2 to 12 letters, digits, - or _";
        return false;
    }
    if (table.search(p.id) != 0) {
        error = "a product with this id already exists";
        return false;
    }
    if (!checkProduct(p, error)) return false;

    p.category = categories[findCategory(p.category)];
    p.price = roundToCents(p.price);
    p.cost = roundToCents(p.cost);
    table.insert(p);
    save();
    return true;
}

bool Inventory::updateProduct(const string& id, const Product& input, string& error) {
    Product* product = table.search(toUpperText(trimText(id)));
    if (product == 0) {
        error = "product not found";
        return false;
    }

    Product p = input;
    p.id = product->id;
    p.brand = cleanText(input.brand);
    p.model = cleanText(input.model);
    p.category = cleanText(input.category);
    if (!checkProduct(p, error)) return false;

    p.category = categories[findCategory(p.category)];
    p.price = roundToCents(p.price);
    p.cost = roundToCents(p.cost);
    *product = p;
    save();
    return true;
}

bool Inventory::removeProduct(const string& id) {
    if (!table.remove(toUpperText(trimText(id)))) return false;
    save();
    return true;
}

bool Inventory::adjustStock(const string& id, int store, int change, string& error) {
    Product* product = table.search(toUpperText(trimText(id)));
    if (product == 0) {
        error = "product not found";
        return false;
    }
    if (store < 0 || store >= storeCount) {
        error = "choose a store";
        return false;
    }
    long long updated = (long long)product->stock[store] + change;
    if (updated < 0) {
        error = "stock cannot go below zero";
        return false;
    }
    if (updated > 1000000) {
        error = "stock cannot be more than 1,000,000";
        return false;
    }
    product->stock[store] = (int)updated;
    save();
    return true;
}

bool Inventory::transferStock(const string& id, int from, int to, int quantity, string& error) {
    Product* product = table.search(toUpperText(trimText(id)));
    if (product == 0) {
        error = "product not found";
        return false;
    }
    if (from < 0 || from >= storeCount || to < 0 || to >= storeCount || from == to) {
        error = "choose two different stores";
        return false;
    }
    if (quantity < 1) {
        error = "quantity must be at least 1";
        return false;
    }
    if (product->stock[from] < quantity) {
        error = string(storeNames[from]) + " has only " + to_string(product->stock[from]) + " of " + product->name();
        return false;
    }

    product->stock[from] -= quantity;
    product->stock[to] += quantity;

    Transfer t;
    t.id = transferLog.empty() ? 1 : transferLog.back().id + 1;
    clockNow(t.date, t.time);
    t.productId = product->id;
    t.productName = product->name();
    t.from = from;
    t.to = to;
    t.quantity = quantity;
    transferLog.push_back(t);
    save();
    return true;
}

bool Inventory::recordSale(const string& id, int store, int quantity, double unitPrice, Sale& sale, string& error) {
    Product* product = table.search(toUpperText(trimText(id)));
    if (product == 0) {
        error = "product not found";
        return false;
    }
    if (store < 0 || store >= storeCount) {
        error = "choose a store";
        return false;
    }
    if (quantity < 1 || quantity > 10000) {
        error = "quantity must be between 1 and 10,000";
        return false;
    }
    if (!(unitPrice > 0) || unitPrice > 1000000) {
        error = "selling price must be greater than zero and at most 1,000,000";
        return false;
    }
    if (product->stock[store] < quantity) {
        error = string(storeNames[store]) + " does not have enough stock";
        return false;
    }

    product->stock[store] -= quantity;

    sale = Sale();
    sale.id = sales.empty() ? 1 : sales.back().id + 1;
    clockNow(sale.date, sale.time);
    sale.productId = product->id;
    sale.productName = product->name();
    sale.category = product->category;
    sale.laptop = product->laptop();
    sale.store = store;
    sale.quantity = quantity;
    sale.unitPrice = roundToCents(unitPrice);
    sale.unitCost = product->cost;
    sales.push_back(sale);
    save();
    return true;
}

const Product* Inventory::findProduct(const string& id) const {
    return table.search(toUpperText(trimText(id)));
}

vector<Product> Inventory::listProducts(const string& search, const string& category, int store,
                                        const string& status, const string& sortBy, const string& order) const {
    vector<Product> all = table.getAllProducts();
    mergeSort(all, idBefore);

    string keyword = toLowerText(trimText(search));
    vector<Product> result;
    for (size_t i = 0; i < all.size(); i++) {
        const Product& p = all[i];
        if (!keyword.empty()) {
            string text = toLowerText(p.id + " " + p.name() + " " + p.category);
            if (text.find(keyword) == string::npos) continue;
        }
        if (!category.empty() && p.category != category) continue;
        if (!status.empty() && status != "all") {
            if (store >= 0) {
                if (stockStatus(p.stock[store]) != status) continue;
            } else if (status == "in") {
                if (stockStatus(p.stock[0]) != "in" || stockStatus(p.stock[1]) != "in") continue;
            } else if (stockStatus(p.stock[0]) != status && stockStatus(p.stock[1]) != status) {
                continue;
            }
        }
        result.push_back(p);
    }

    bool ascending = order != "desc";
    if (sortBy == "price") {
        mergeSort(result, [ascending](const Product& a, const Product& b) {
            return ascending ? a.price < b.price : a.price > b.price;
        });
    } else if (sortBy == "cost") {
        mergeSort(result, [ascending](const Product& a, const Product& b) {
            return ascending ? a.cost < b.cost : a.cost > b.cost;
        });
    } else if (sortBy == "quantity") {
        mergeSort(result, [ascending, store](const Product& a, const Product& b) {
            int x = store >= 0 ? a.stock[store] : a.total();
            int y = store >= 0 ? b.stock[store] : b.total();
            return ascending ? x < y : x > y;
        });
    } else if (sortBy == "name") {
        mergeSort(result, [ascending](const Product& a, const Product& b) {
            string x = toLowerText(a.name());
            string y = toLowerText(b.name());
            return ascending ? x < y : x > y;
        });
    } else if (!ascending) {
        mergeSort(result, [](const Product& a, const Product& b) { return a.id > b.id; });
    }
    return result;
}

vector<Sale> Inventory::listSales(const string& from, const string& to, int store,
                                  const string& productId, const string& search) const {
    string keyword = toLowerText(trimText(search));
    string wantedId = toUpperText(trimText(productId));
    vector<Sale> result;
    for (size_t i = 0; i < sales.size(); i++) {
        const Sale& s = sales[i];
        if (!from.empty() && s.date < from) continue;
        if (!to.empty() && s.date > to) continue;
        if (store >= 0 && s.store != store) continue;
        if (!wantedId.empty() && s.productId != wantedId) continue;
        if (!keyword.empty() && toLowerText(s.productId + " " + s.productName + " " + s.category).find(keyword) == string::npos) continue;
        result.push_back(s);
    }
    mergeSort(result, saleNewer);
    return result;
}

Totals Inventory::totalsOf(const vector<Sale>& list) {
    Totals totals;
    for (size_t i = 0; i < list.size(); i++) totals.add(list[i]);
    return totals;
}

Analytics Inventory::analytics(const string& month) const {
    Analytics a;
    a.month = month;
    a.currentMonth = thisMonth();

    map<string, Row> months;
    map<string, Row> cats;
    map<string, Row> products;
    Row stores[storeCount];

    for (size_t i = 0; i < sales.size(); i++) {
        const Sale& s = sales[i];
        string key = s.date.substr(0, 7);
        Row& monthRow = months[key];
        monthRow.key = key;
        monthRow.totals.add(s);

        if (!month.empty() && key != month) continue;
        a.totals.add(s);
        stores[s.store].totals.add(s);

        Row& categoryRow = cats[s.category];
        categoryRow.key = s.category;
        categoryRow.name = s.category;
        categoryRow.laptop = s.laptop;
        categoryRow.totals.add(s);

        Row& productRow = products[s.productId];
        productRow.key = s.productId;
        productRow.name = s.productName;
        productRow.category = s.category;
        productRow.laptop = s.laptop;
        productRow.totals.add(s);
    }

    vector<Product> current = table.getAllProducts();
    for (size_t i = 0; i < current.size(); i++) {
        Row& row = products[current[i].id];
        row.key = current[i].id;
        row.name = current[i].name();
        row.category = current[i].category;
        row.laptop = current[i].laptop();
    }

    for (map<string, Row>::iterator it = months.begin(); it != months.end(); ++it) a.months.push_back(it->second);
    for (int i = 0; i < storeCount; i++) {
        stores[i].key = to_string(i);
        stores[i].name = storeNames[i];
        a.stores.push_back(stores[i]);
    }
    for (map<string, Row>::iterator it = cats.begin(); it != cats.end(); ++it) a.categories.push_back(it->second);
    for (map<string, Row>::iterator it = products.begin(); it != products.end(); ++it) a.products.push_back(it->second);

    mergeSort(a.categories, categoryRowBefore);
    mergeSort(a.products, rowBefore);
    return a;
}

Summary Inventory::summary() const {
    Summary s;
    s.productCount = (int)table.size();
    s.currentMonth = thisMonth();
    s.buckets = table.bucketCount();
    s.loadFactor = table.loadFactor();
    s.longestChain = table.longestChain();
    s.collisions = table.collidingBuckets();

    for (int i = 0; i < storeCount; i++) {
        for (size_t c = 0; c < categories.size(); c++) {
            CategoryInfo info;
            info.name = categories[c];
            info.count = 0;
            info.value = 0;
            s.stores[i].categories.push_back(info);
        }
    }

    vector<Product> all = table.getAllProducts();
    mergeSort(all, idBefore);
    for (size_t i = 0; i < all.size(); i++) {
        const Product& p = all[i];
        int category = findCategory(p.category);
        for (int store = 0; store < storeCount; store++) {
            StoreSummary& sum = s.stores[store];
            int quantity = p.stock[store];
            sum.units += quantity;
            sum.retailValue += p.price * quantity;
            sum.costValue += p.cost * quantity;
            if (quantity > 0) sum.stocked++;
            if (category >= 0) {
                sum.categories[category].count += quantity;
                sum.categories[category].value += p.price * quantity;
            }
            if (quantity == 0) sum.out++;
            else if (quantity <= lowStockLimit) sum.low++;
            if (quantity <= lowStockLimit) {
                Alert alert;
                alert.id = p.id;
                alert.name = p.name();
                alert.store = store;
                alert.quantity = quantity;
                s.alerts.push_back(alert);
            }
        }
    }
    mergeSort(s.alerts, alertBefore);
    return s;
}

vector<CategoryInfo> Inventory::categoryInfo() const {
    vector<CategoryInfo> info;
    for (size_t i = 0; i < categories.size(); i++) {
        CategoryInfo item;
        item.name = categories[i];
        item.count = 0;
        item.value = 0;
        info.push_back(item);
    }

    vector<Product> all = table.getAllProducts();
    for (size_t i = 0; i < all.size(); i++) {
        int index = findCategory(all[i].category);
        if (index >= 0) {
            info[index].count++;
            info[index].value += all[i].value();
        }
    }
    return info;
}

bool Inventory::addCategory(const string& name, string& error) {
    string clean = cleanText(name);
    if (!checkCategoryName(clean, error)) return false;
    if (findCategory(clean) >= 0) {
        error = "this category already exists";
        return false;
    }
    categories.push_back(clean);
    sortCategories();
    save();
    return true;
}

bool Inventory::renameCategory(const string& oldName, const string& newName, string& error) {
    int index = findCategory(oldName);
    if (index < 0) {
        error = "category not found";
        return false;
    }
    if (categories[index] == "Laptops") {
        error = "the laptops category is used for sales reports and cannot be renamed";
        return false;
    }

    string clean = cleanText(newName);
    if (!checkCategoryName(clean, error)) return false;
    int other = findCategory(clean);
    if (other >= 0 && other != index) {
        error = "a category with this name already exists";
        return false;
    }

    string previous = categories[index];
    categories[index] = clean;

    vector<Product> all = table.getAllProducts();
    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].category == previous) table.search(all[i].id)->category = clean;
    }
    for (size_t i = 0; i < sales.size(); i++) {
        if (sales[i].category == previous) sales[i].category = clean;
    }

    sortCategories();
    save();
    return true;
}

bool Inventory::removeCategory(const string& name, string& error) {
    int index = findCategory(name);
    if (index < 0) {
        error = "category not found";
        return false;
    }
    if (categories[index] == "Laptops") {
        error = "the laptops category is used for sales reports and cannot be deleted";
        return false;
    }

    vector<CategoryInfo> info = categoryInfo();
    if (info[index].count > 0) {
        error = "this category still has products, move or delete them first";
        return false;
    }

    categories.erase(categories.begin() + index);
    save();
    return true;
}
