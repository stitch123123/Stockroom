#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <cstddef>
#include <string>
#include <vector>
#include "Product.h"
using namespace std;

class HashTable {
public:
    explicit HashTable(size_t initialBuckets = 11);
    ~HashTable();
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    bool insert(const Product& product);
    Product* search(const string& id);
    const Product* search(const string& id) const;
    bool remove(const string& id);
    void clear();

    size_t size() const { return count_; }
    bool isEmpty() const { return count_ == 0; }
    size_t bucketCount() const { return bucketCount_; }
    double loadFactor() const;
    size_t longestChain() const;
    size_t collidingBuckets() const;
    vector<Product> getAllProducts() const;

private:
    struct Node {
        Product data;
        Node* next;
        explicit Node(const Product& product) : data(product), next(0) {}
    };

    Node** buckets_;
    size_t bucketCount_;
    size_t count_;

    size_t hashIndex(const string& key, size_t buckets) const;
    void rehash();
};

#endif
