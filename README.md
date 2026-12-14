# stockroom

inventory and sales system for a computer and electronics business with two stores. the c++ program is the backend: it keeps the products, per-store stock, sales and transfers, does every calculation, and serves `index.html` plus a json api on `http://localhost:8080` (pass a port as the first argument to change it). run it from the project folder so it finds `index.html` and `inventory.txt`.

## files

| file | purpose |
|---|---|
| `Product.h` | product (brand, model, category, selling price, purchase cost, stock in each store), store names, low-stock limit (3 units) |
| `HashTable.h`, `HashTable.cpp` | hand-written hash table with separate chaining and rehashing, keyed by product id |
| `Sorting.h` | hand-written stable merge sort used for every ordering (products, sales, alerts, analytics rows) |
| `Inventory.h`, `Inventory.cpp` | stock changes, sales, transfers, search, filters, analytics, categories, saving to `inventory.txt` |
| `Api.h`, `Api.cpp` | routes and json responses |
| `Server.h`, `Server.cpp` | minimal http server bound to localhost only |
| `Text.h`, `main.cpp` | helpers and entry point |
| `index.html` | the interface (dashboard, inventory, products, stores, sales, transactions, analytics) |
| `tests/unit_tests.cpp` | checks for the hash table and the merge sort |

## how the interface maps to the backend

| page | backend operations |
|---|---|
| dashboard | `GET /api/stats`, `GET /api/analytics`, `GET /api/sales` |
| inventory | `GET /api/products` (search, category, store, status, sort), `POST /api/products/{id}/stock` |
| products | add, edit and delete products, categories |
| stores | per-store totals, `POST /api/transfers`, `GET /api/transfers` |
| sales | `GET /api/products`, `GET /api/products/{id}`, `POST /api/sales` |
| transactions | `GET /api/sales` (date range, store, product, search) with backend totals |
| analytics | `GET /api/analytics?month=` (totals, monthly history, stores, categories, per-product performance) |

a sale is rejected by the backend when the chosen store lacks stock. the error names the other store's quantity, or says the product is out of stock in both stores. selling below purchase cost is allowed and shows as negative profit. a product counts as a laptop when its category is `Laptops`, which cannot be renamed or deleted.

## data

on first start the backend creates 24 products (the laptops and components of the brief) with stock split between the stores, and about 110 sample sales spread over the last six months so the charts and monthly reports have history. these sample sales are stored as normal records in `inventory.txt`. delete that file before the first start (or remove its `S` lines) to begin with an empty sales history. a file from the previous single-store version is renamed to `inventory.txt.old` and replaced.

## complexity

n is the number of products, s the number of sales, m the number of buckets (load factor stays at 0.75 or below).

| operation | average | worst | extra space |
|---|---|---|---|
| find, add, edit, delete product, change stock, transfer | O(1) | O(n) | O(1) |
| record a sale | O(1) plus saving the file | O(n) | O(1) |
| list and filter products | O(n log n) | O(n log n) | O(n) |
| list and filter sales | O(s log s) | O(s log s) | O(s) |
| analytics | O((s + n) log (s + n)) | same | O(s + n) |
