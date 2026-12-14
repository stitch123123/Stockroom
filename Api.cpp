#include "Api.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include "Text.h"
using namespace std;

namespace {

string quote(const string& text) {
    string result = "\"";
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == '"') {
            result += "\\\"";
        } else if (c == '\\') {
            result += "\\\\";
        } else if (c < 0x20) {
            char buffer[8];
            snprintf(buffer, sizeof(buffer), "\\u%04x", c);
            result += buffer;
        } else {
            result += (char)c;
        }
    }
    return result + "\"";
}

string money(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
}

string productJson(const Product& p) {
    ostringstream out;
    out << "{\"id\":" << quote(p.id)
        << ",\"name\":" << quote(p.name())
        << ",\"brand\":" << quote(p.brand)
        << ",\"model\":" << quote(p.model)
        << ",\"category\":" << quote(p.category)
        << ",\"laptop\":" << (p.laptop() ? "true" : "false")
        << ",\"price\":" << money(p.price)
        << ",\"cost\":" << money(p.cost)
        << ",\"stock\":[" << p.stock[0] << "," << p.stock[1] << "]"
        << ",\"statuses\":[" << quote(stockStatus(p.stock[0])) << "," << quote(stockStatus(p.stock[1])) << "]"
        << ",\"total\":" << p.total()
        << ",\"value\":" << money(p.value())
        << ",\"costValue\":" << money(p.costValue())
        << ",\"status\":" << quote(p.status()) << "}";
    return out.str();
}

string productsJson(const vector<Product>& products) {
    string result = "[";
    for (size_t i = 0; i < products.size(); i++) {
        if (i > 0) result += ",";
        result += productJson(products[i]);
    }
    return result + "]";
}

string saleJson(const Sale& s) {
    ostringstream out;
    out << "{\"id\":" << s.id
        << ",\"date\":" << quote(s.date)
        << ",\"time\":" << quote(s.time)
        << ",\"productId\":" << quote(s.productId)
        << ",\"productName\":" << quote(s.productName)
        << ",\"category\":" << quote(s.category)
        << ",\"laptop\":" << (s.laptop ? "true" : "false")
        << ",\"store\":" << s.store
        << ",\"storeName\":" << quote(storeNames[s.store])
        << ",\"quantity\":" << s.quantity
        << ",\"unitPrice\":" << money(s.unitPrice)
        << ",\"unitCost\":" << money(s.unitCost)
        << ",\"revenue\":" << money(s.revenue())
        << ",\"profit\":" << money(s.profit()) << "}";
    return out.str();
}

string totalsJson(const Totals& t) {
    ostringstream out;
    out << "{\"revenue\":" << money(t.revenue)
        << ",\"profit\":" << money(t.profit)
        << ",\"units\":" << t.units
        << ",\"laptops\":" << t.laptops
        << ",\"components\":" << t.components
        << ",\"laptopRevenue\":" << money(t.laptopRevenue)
        << ",\"transactions\":" << t.transactions << "}";
    return out.str();
}

string rowJson(const Row& r) {
    ostringstream out;
    out << "{\"key\":" << quote(r.key)
        << ",\"name\":" << quote(r.name)
        << ",\"category\":" << quote(r.category)
        << ",\"laptop\":" << (r.laptop ? "true" : "false")
        << ",\"totals\":" << totalsJson(r.totals) << "}";
    return out.str();
}

string rowsJson(const vector<Row>& rows) {
    string result = "[";
    for (size_t i = 0; i < rows.size(); i++) {
        if (i > 0) result += ",";
        result += rowJson(rows[i]);
    }
    return result + "]";
}

string categoriesJson(const vector<CategoryInfo>& info) {
    string body = "[";
    for (size_t i = 0; i < info.size(); i++) {
        if (i > 0) body += ",";
        body += "{\"name\":" + quote(info[i].name) + ",\"count\":" + to_string(info[i].count) +
                ",\"value\":" + money(info[i].value) + "}";
    }
    return body + "]";
}

Response reply(int status, const string& body) {
    Response response;
    response.status = status;
    response.body = body;
    return response;
}

Response fail(int status, const string& message) {
    return reply(status, "{\"error\":" + quote(message) + "}");
}

string field(const map<string, string>& values, const string& key) {
    map<string, string>::const_iterator it = values.find(key);
    return it == values.end() ? "" : it->second;
}

bool parseNumber(const string& text, double& value) {
    string clean = trimText(text);
    if (clean.empty()) return false;
    char* end = 0;
    value = strtod(clean.c_str(), &end);
    return *end == '\0' && isfinite(value);
}

bool parseWhole(const string& text, int& value) {
    string clean = trimText(text);
    size_t start = (!clean.empty() && (clean[0] == '-' || clean[0] == '+')) ? 1 : 0;
    if (clean.size() == start || clean.size() - start > 9) return false;
    for (size_t i = start; i < clean.size(); i++) {
        if (!isdigit((unsigned char)clean[i])) return false;
    }
    value = atoi(clean.c_str());
    return true;
}

int storeFilter(const string& text) {
    int store = -1;
    if (parseWhole(text, store) && store >= 0 && store < storeCount) return store;
    return -1;
}

bool validMonth(const string& month) {
    if (month.empty()) return true;
    if (month.size() != 7 || month[4] != '-') return false;
    for (size_t i = 0; i < month.size(); i++) {
        if (i != 4 && !isdigit((unsigned char)month[i])) return false;
    }
    return true;
}

vector<string> splitPath(const string& path) {
    vector<string> parts;
    size_t start = 0;
    while (start <= path.size()) {
        size_t end = path.find('/', start);
        if (end == string::npos) end = path.size();
        string piece = path.substr(start, end - start);
        if (!piece.empty()) parts.push_back(urlDecode(piece, false));
        start = end + 1;
    }
    return parts;
}

bool localHost(const string& host) {
    string name = toLowerText(host);
    size_t colon = name.find(':');
    if (colon != string::npos) name = name.substr(0, colon);
    return name == "localhost" || name == "127.0.0.1";
}

string units(int count, const string& name) {
    if (count == 0) return "no units of " + name;
    return (count == 1 ? string("only 1 unit of ") : "only " + to_string(count) + " units of ") + name;
}

}

Api::Api(Inventory& inventory, const string& pageFile) : inventory(inventory), pageFile(pageFile) {}

Response Api::handle(const Request& request) {
    map<string, string>::const_iterator host = request.headers.find("host");
    if (host != request.headers.end() && !localHost(host->second)) return fail(403, "forbidden");

    const string& method = request.method;

    if (request.path == "/" || request.path == "/index.html") {
        if (method != "GET") return fail(405, "method not allowed");
        return page();
    }

    vector<string> parts = splitPath(request.path);
    if (parts.size() < 2 || parts[0] != "api") return fail(404, "not found");

    if (method != "GET") {
        map<string, string>::const_iterator marker = request.headers.find("x-requested-with");
        if (marker == request.headers.end() || marker->second != "inventory") return fail(403, "forbidden");
    }

    if (parts[1] == "products") {
        if (parts.size() == 2) {
            if (method == "GET") return listProducts(request);
            if (method == "POST") return createProduct(request);
        } else if (parts.size() == 3) {
            if (method == "GET") return getProduct(parts[2]);
            if (method == "PUT") return updateProduct(parts[2], request);
            if (method == "DELETE") return deleteProduct(parts[2]);
        } else if (parts.size() == 4 && parts[3] == "stock" && method == "POST") {
            return changeStock(parts[2], request);
        }
    } else if (parts[1] == "transfers" && parts.size() == 2) {
        if (method == "GET") return listTransfers();
        if (method == "POST") return transfer(request);
    } else if (parts[1] == "sales" && parts.size() == 2) {
        if (method == "GET") return listSales(request);
        if (method == "POST") return sell(request);
    } else if (parts[1] == "stats" && parts.size() == 2 && method == "GET") {
        return stats();
    } else if (parts[1] == "analytics" && parts.size() == 2 && method == "GET") {
        return analytics(request);
    } else if (parts[1] == "categories") {
        if (parts.size() == 2) {
            if (method == "GET") return listCategories();
            if (method == "POST") return createCategory(request);
        } else if (parts.size() == 3) {
            if (method == "PUT") return renameCategory(parts[2], request);
            if (method == "DELETE") return deleteCategory(parts[2]);
        }
    }
    return fail(404, "not found");
}

Response Api::page() const {
    ifstream in(pageFile.c_str(), ios::binary);
    if (!in) return fail(500, "index.html was not found next to the program");
    ostringstream content;
    content << in.rdbuf();
    Response response;
    response.type = "text/html; charset=utf-8";
    response.body = content.str();
    return response;
}

Response Api::finish(const Response& response) const {
    if (inventory.saved()) return response;
    return fail(500, "the change was applied but could not be saved to disk");
}

Response Api::listProducts(const Request& request) const {
    vector<Product> products = inventory.listProducts(
        field(request.query, "search"), field(request.query, "category"), storeFilter(field(request.query, "store")),
        field(request.query, "status"), field(request.query, "sort"), field(request.query, "order"));
    return reply(200, productsJson(products));
}

Response Api::getProduct(const string& id) const {
    const Product* product = inventory.findProduct(id);
    if (product == 0) return fail(404, "product not found");
    return reply(200, productJson(*product));
}

bool readProduct(const Request& request, Product& product, string& error) {
    int first = 0;
    int second = 0;
    if (!parseNumber(field(request.form, "price"), product.price)) {
        error = "price must be a number";
        return false;
    }
    if (!parseNumber(field(request.form, "cost"), product.cost)) {
        error = "purchase cost must be a number";
        return false;
    }
    if (!parseWhole(field(request.form, "stock0"), first) || !parseWhole(field(request.form, "stock1"), second)) {
        error = "quantities must be whole numbers";
        return false;
    }
    product.id = field(request.form, "id");
    product.brand = field(request.form, "brand");
    product.model = field(request.form, "model");
    product.category = field(request.form, "category");
    product.stock[0] = first;
    product.stock[1] = second;
    return true;
}

Response Api::createProduct(const Request& request) {
    Product product;
    string error;
    if (!readProduct(request, product, error)) return fail(400, error);
    if (inventory.findProduct(product.id) != 0) return fail(409, "a product with this id already exists");
    if (!inventory.addProduct(product, error)) return fail(400, error);
    return finish(reply(201, productJson(*inventory.findProduct(product.id))));
}

Response Api::updateProduct(const string& id, const Request& request) {
    if (inventory.findProduct(id) == 0) return fail(404, "product not found");
    Product product;
    string error;
    if (!readProduct(request, product, error)) return fail(400, error);
    if (!inventory.updateProduct(id, product, error)) return fail(400, error);
    return finish(reply(200, productJson(*inventory.findProduct(id))));
}

Response Api::deleteProduct(const string& id) {
    if (!inventory.removeProduct(id)) return fail(404, "product not found");
    return finish(reply(200, "{\"deleted\":true}"));
}

Response Api::changeStock(const string& id, const Request& request) {
    if (inventory.findProduct(id) == 0) return fail(404, "product not found");
    int store = 0;
    int change = 0;
    if (!parseWhole(field(request.form, "store"), store)) return fail(400, "choose a store");
    if (!parseWhole(field(request.form, "change"), change)) return fail(400, "change must be a whole number");
    string error;
    if (!inventory.adjustStock(id, store, change, error)) return fail(400, error);
    return finish(reply(200, productJson(*inventory.findProduct(id))));
}

Response Api::transfer(const Request& request) {
    string id = field(request.form, "id");
    if (inventory.findProduct(id) == 0) return fail(404, "product not found");
    int from = 0;
    int to = 0;
    int quantity = 0;
    if (!parseWhole(field(request.form, "from"), from) || !parseWhole(field(request.form, "to"), to)) {
        return fail(400, "choose two different stores");
    }
    if (!parseWhole(field(request.form, "quantity"), quantity)) return fail(400, "quantity must be a whole number");
    string error;
    if (!inventory.transferStock(id, from, to, quantity, error)) return fail(400, error);
    return finish(reply(200, productJson(*inventory.findProduct(id))));
}

Response Api::listTransfers() const {
    const vector<Transfer>& log = inventory.transfers();
    string body = "[";
    for (size_t i = log.size(); i > 0; i--) {
        const Transfer& t = log[i - 1];
        if (i != log.size()) body += ",";
        body += "{\"id\":" + to_string(t.id) + ",\"date\":" + quote(t.date) + ",\"time\":" + quote(t.time) +
                ",\"productId\":" + quote(t.productId) + ",\"productName\":" + quote(t.productName) +
                ",\"from\":" + quote(storeNames[t.from]) + ",\"to\":" + quote(storeNames[t.to]) +
                ",\"quantity\":" + to_string(t.quantity) + "}";
        if (log.size() - i >= 29) break;
    }
    return reply(200, body + "]");
}

Response Api::sell(const Request& request) {
    string id = field(request.form, "id");
    const Product* product = inventory.findProduct(id);
    if (product == 0) return fail(404, "product not found");

    int store = 0;
    int quantity = 0;
    double price = 0;
    if (!parseWhole(field(request.form, "store"), store) || store < 0 || store >= storeCount) return fail(400, "choose a store");
    if (!parseWhole(field(request.form, "quantity"), quantity) || quantity < 1) return fail(400, "quantity must be a whole number of at least 1");
    if (!parseNumber(field(request.form, "price"), price)) return fail(400, "selling price must be a number");

    int have = product->stock[store];
    if (have < quantity) {
        int other = 1 - store;
        int otherHave = product->stock[other];
        string message;
        if (have == 0 && otherHave == 0) {
            message = product->name() + " is out of stock in both stores";
        } else {
            message = string(storeNames[store]) + " has " + units(have, product->name());
            if (otherHave >= quantity) message += ", but " + string(storeNames[other]) + " has " + to_string(otherHave) + " available";
            else if (otherHave > 0) message += ", and " + string(storeNames[other]) + " has " + units(otherHave, "it");
            else message += ", and " + string(storeNames[other]) + " has none";
        }
        ostringstream out;
        out << "{\"error\":" << quote(message) << ",\"store\":" << store << ",\"available\":" << have
            << ",\"otherStore\":" << other << ",\"otherAvailable\":" << otherHave << "}";
        return reply(409, out.str());
    }

    Sale sale;
    string error;
    if (!inventory.recordSale(id, store, quantity, price, sale, error)) return fail(400, error);
    return finish(reply(201, "{\"sale\":" + saleJson(sale) + ",\"product\":" + productJson(*inventory.findProduct(id)) + "}"));
}

Response Api::listSales(const Request& request) const {
    vector<Sale> sales = inventory.listSales(
        field(request.query, "from"), field(request.query, "to"), storeFilter(field(request.query, "store")),
        field(request.query, "product"), field(request.query, "search"));
    Totals totals = Inventory::totalsOf(sales);

    int limit = 0;
    parseWhole(field(request.query, "limit"), limit);
    size_t shown = (limit > 0 && (size_t)limit < sales.size()) ? (size_t)limit : sales.size();

    string body = "{\"count\":" + to_string(sales.size()) + ",\"totals\":" + totalsJson(totals) + ",\"sales\":[";
    for (size_t i = 0; i < shown; i++) {
        if (i > 0) body += ",";
        body += saleJson(sales[i]);
    }
    return reply(200, body + "]}");
}

Response Api::stats() const {
    Summary s = inventory.summary();
    ostringstream out;
    out << "{\"productCount\":" << s.productCount
        << ",\"currentMonth\":" << quote(s.currentMonth)
        << ",\"lowStockLimit\":" << lowStockLimit
        << ",\"stores\":[";
    for (int i = 0; i < storeCount; i++) {
        const StoreSummary& st = s.stores[i];
        if (i > 0) out << ",";
        out << "{\"index\":" << i << ",\"name\":" << quote(storeNames[i])
            << ",\"units\":" << st.units << ",\"stocked\":" << st.stocked
            << ",\"low\":" << st.low << ",\"out\":" << st.out
            << ",\"retailValue\":" << money(st.retailValue) << ",\"costValue\":" << money(st.costValue)
            << ",\"categories\":" << categoriesJson(st.categories) << "}";
    }
    out << "],\"alerts\":[";
    for (size_t i = 0; i < s.alerts.size(); i++) {
        const Alert& a = s.alerts[i];
        if (i > 0) out << ",";
        out << "{\"id\":" << quote(a.id) << ",\"name\":" << quote(a.name) << ",\"store\":" << a.store
            << ",\"storeName\":" << quote(storeNames[a.store]) << ",\"quantity\":" << a.quantity
            << ",\"status\":" << quote(stockStatus(a.quantity)) << "}";
    }
    out << "],\"storage\":{\"buckets\":" << s.buckets << ",\"loadFactor\":" << money(s.loadFactor)
        << ",\"longestChain\":" << s.longestChain << ",\"collisions\":" << s.collisions << "}}";
    return reply(200, out.str());
}

Response Api::analytics(const Request& request) const {
    string month = field(request.query, "month");
    if (!validMonth(month)) return fail(400, "month must look like 2026-07");
    Analytics a = inventory.analytics(month);
    string body = "{\"month\":" + quote(a.month) + ",\"currentMonth\":" + quote(a.currentMonth) +
                  ",\"totals\":" + totalsJson(a.totals) + ",\"months\":" + rowsJson(a.months) +
                  ",\"stores\":" + rowsJson(a.stores) + ",\"categories\":" + rowsJson(a.categories) +
                  ",\"products\":" + rowsJson(a.products) + "}";
    return reply(200, body);
}

Response Api::listCategories() const {
    return reply(200, categoriesJson(inventory.categoryInfo()));
}

Response Api::createCategory(const Request& request) {
    string error;
    if (!inventory.addCategory(field(request.form, "name"), error)) return fail(400, error);
    return finish(reply(201, "{\"created\":true}"));
}

Response Api::renameCategory(const string& name, const Request& request) {
    string error;
    if (!inventory.renameCategory(name, field(request.form, "name"), error)) {
        return fail(error == "category not found" ? 404 : 400, error);
    }
    return finish(reply(200, "{\"renamed\":true}"));
}

Response Api::deleteCategory(const string& name) {
    string error;
    if (!inventory.removeCategory(name, error)) {
        return fail(error == "category not found" ? 404 : 400, error);
    }
    return finish(reply(200, "{\"deleted\":true}"));
}
