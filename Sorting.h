#ifndef SORTING_H
#define SORTING_H

#include <vector>
using namespace std;

template <typename T, typename Compare>
void mergeRange(vector<T>& items, vector<T>& temp, int low, int high, Compare before) {
    if (low >= high) return;
    int mid = low + (high - low) / 2;
    mergeRange(items, temp, low, mid, before);
    mergeRange(items, temp, mid + 1, high, before);

    int left = low;
    int right = mid + 1;
    int k = low;
    while (left <= mid && right <= high) {
        if (before(items[right], items[left])) temp[k++] = items[right++];
        else temp[k++] = items[left++];
    }
    while (left <= mid) temp[k++] = items[left++];
    while (right <= high) temp[k++] = items[right++];
    for (int i = low; i <= high; i++) items[i] = temp[i];
}

template <typename T, typename Compare>
void mergeSort(vector<T>& items, Compare before) {
    if (items.size() < 2) return;
    vector<T> temp(items.size());
    mergeRange(items, temp, 0, (int)items.size() - 1, before);
}

#endif
