#include "HashTable.h"
using namespace std;

namespace {

const double maxLoadFactor = 0.75;

bool isPrime(size_t n) {
    if (n < 2) return false;
    for (size_t d = 2; d * d <= n; d++) {
        if (n % d == 0) return false;
    }
    return true;
}

size_t nextPrime(size_t n) {
    while (!isPrime(n)) n++;
    return n;
}

}

HashTable::HashTable(size_t initialBuckets)
    : buckets_(0), bucketCount_(nextPrime(initialBuckets < 3 ? 3 : initialBuckets)), count_(0) {
    buckets_ = new Node*[bucketCount_]();
}

HashTable::~HashTable() {
    clear();
    delete[] buckets_;
}

size_t HashTable::hashIndex(const string& key, size_t buckets) const {
    unsigned long long hash = 5381;
    for (size_t i = 0; i < key.size(); i++) {
        hash = hash * 33 + (unsigned char)key[i];
    }
    return (size_t)(hash % buckets);
}

double HashTable::loadFactor() const {
    return (double)count_ / (double)bucketCount_;
}

bool HashTable::insert(const Product& product) {
    if (search(product.id) != 0) return false;

    size_t index = hashIndex(product.id, bucketCount_);
    Node* node = new Node(product);
    node->next = buckets_[index];
    buckets_[index] = node;
    count_++;

    if (loadFactor() > maxLoadFactor) rehash();
    return true;
}

Product* HashTable::search(const string& id) {
    Node* current = buckets_[hashIndex(id, bucketCount_)];
    while (current != 0) {
        if (current->data.id == id) return &current->data;
        current = current->next;
    }
    return 0;
}

const Product* HashTable::search(const string& id) const {
    const Node* current = buckets_[hashIndex(id, bucketCount_)];
    while (current != 0) {
        if (current->data.id == id) return &current->data;
        current = current->next;
    }
    return 0;
}

bool HashTable::remove(const string& id) {
    size_t index = hashIndex(id, bucketCount_);
    Node* current = buckets_[index];
    Node* previous = 0;
    while (current != 0) {
        if (current->data.id == id) {
            if (previous == 0) buckets_[index] = current->next;
            else previous->next = current->next;
            delete current;
            count_--;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

void HashTable::clear() {
    for (size_t i = 0; i < bucketCount_; i++) {
        Node* current = buckets_[i];
        while (current != 0) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        buckets_[i] = 0;
    }
    count_ = 0;
}

void HashTable::rehash() {
    size_t newCount = nextPrime(bucketCount_ * 2 + 1);
    Node** newBuckets = new Node*[newCount]();

    for (size_t i = 0; i < bucketCount_; i++) {
        Node* current = buckets_[i];
        while (current != 0) {
            Node* next = current->next;
            size_t index = hashIndex(current->data.id, newCount);
            current->next = newBuckets[index];
            newBuckets[index] = current;
            current = next;
        }
    }

    delete[] buckets_;
    buckets_ = newBuckets;
    bucketCount_ = newCount;
}

size_t HashTable::longestChain() const {
    size_t longest = 0;
    for (size_t i = 0; i < bucketCount_; i++) {
        size_t length = 0;
        for (const Node* node = buckets_[i]; node != 0; node = node->next) length++;
        if (length > longest) longest = length;
    }
    return longest;
}

size_t HashTable::collidingBuckets() const {
    size_t result = 0;
    for (size_t i = 0; i < bucketCount_; i++) {
        if (buckets_[i] != 0 && buckets_[i]->next != 0) result++;
    }
    return result;
}

vector<Product> HashTable::getAllProducts() const {
    vector<Product> all;
    all.reserve(count_);
    for (size_t i = 0; i < bucketCount_; i++) {
        for (const Node* node = buckets_[i]; node != 0; node = node->next) {
            all.push_back(node->data);
        }
    }
    return all;
}
