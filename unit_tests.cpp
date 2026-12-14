#include <cstdlib>
#include <iostream>
#include "HashTable.h"
#include "Sorting.h"
using namespace std;

int failures = 0;

void check(bool condition, const string& name) {
    cout << (condition ? "pass  " : "FAIL  ") << name << endl;
    if (!condition) failures++;
}

int main() {
    HashTable table(3);
    check(table.isEmpty(), "new table is empty");
    check(table.search("A1") == 0, "search in empty table finds nothing");
    check(!table.remove("A1"), "remove from empty table fails");

    bool inserted = true;
    for (int i = 0; i < 5000; i++) {
        inserted = inserted && table.insert(Product("ID" + to_string(i), "brand", "model", "tools", 1.0 + i, 1.0, i, 0));
    }
    check(inserted && table.size() == 5000, "5000 products inserted while the table grows");
    check(!table.insert(Product("ID42", "brand", "model", "tools", 1, 1, 1, 0)), "duplicate id is rejected");
    check(table.loadFactor() <= 0.75, "load factor stays within the limit");

    bool found = true;
    for (int i = 0; i < 5000; i++) {
        const Product* p = table.search("ID" + to_string(i));
        found = found && p != 0 && p->stock[0] == i;
    }
    check(found, "every product is found with its own data");
    check(table.search("ID5000") == 0, "missing id is not found");

    table.search("ID7")->price = 99.5;
    check(table.search("ID7")->price == 99.5, "update through the pointer is kept");

    bool removed = true;
    for (int i = 0; i < 5000; i += 2) removed = removed && table.remove("ID" + to_string(i));
    check(removed && table.size() == 2500, "half of the products removed");
    check(!table.remove("ID0"), "removing twice fails the second time");
    check(table.getAllProducts().size() == 2500, "getAllProducts matches size");
    table.clear();
    check(table.isEmpty(), "clear empties the table");

    srand(7);
    vector<Product> items;
    for (int i = 0; i < 1000; i++) {
        items.push_back(Product("S" + to_string(i), "brand", "model", "tools", (rand() % 5000) / 100.0 + 0.01, 1.0, rand() % 50, 0));
    }

    vector<Product> byPrice = items;
    mergeSort(byPrice, [](const Product& a, const Product& b) { return a.price < b.price; });
    bool ascending = true;
    for (size_t i = 1; i < byPrice.size(); i++) ascending = ascending && byPrice[i - 1].price <= byPrice[i].price;
    check(ascending, "sorted by price ascending");

    vector<Product> byQuantity = items;
    mergeSort(byQuantity, [](const Product& a, const Product& b) { return a.stock[0] > b.stock[0]; });
    bool descending = true;
    bool stable = true;
    for (size_t i = 1; i < byQuantity.size(); i++) {
        descending = descending && byQuantity[i - 1].stock[0] >= byQuantity[i].stock[0];
        if (byQuantity[i - 1].stock[0] == byQuantity[i].stock[0]) {
            stable = stable && atoi(byQuantity[i - 1].id.c_str() + 1) < atoi(byQuantity[i].id.c_str() + 1);
        }
    }
    check(descending, "sorted by quantity descending");
    check(stable, "equal quantities keep their earlier order");

    vector<Product> none;
    vector<Product> single(1, Product("Z1", "brand", "model", "tools", 1, 1, 1, 0));
    mergeSort(none, [](const Product& a, const Product& b) { return a.price < b.price; });
    mergeSort(single, [](const Product& a, const Product& b) { return a.price < b.price; });
    check(none.empty() && single.size() == 1, "empty and single element lists are handled");

    cout << (failures == 0 ? "all tests passed" : "some tests failed") << endl;
    return failures == 0 ? 0 : 1;
}
