#ifndef DSA_ALGORITHMS_H
#define DSA_ALGORITHMS_H

#include <cstddef>
#include <vector>

namespace dsa {

// Ham de quy sap xep tron tren doan [left, right] (dung chung mang phu aux).
template <typename T, typename Compare>
void mergeSortStep(std::vector<T>& arr, std::vector<T>& aux, int left, int right, Compare comp) {
    if (left >= right) return;

    int mid = left + (right - left) / 2;  // Tranh tran so nguyen
    mergeSortStep(arr, aux, left, mid, comp);
    mergeSortStep(arr, aux, mid + 1, right, comp);

    // Kiem tra ranh gioi: neu 2 nua da dung thu tu thi bo qua buoc tron (dat O(s) khi da sap).
    if (!comp(arr[mid + 1], arr[mid])) return;

    int i = left;
    int j = mid + 1;
    int k = left;
    while (i <= mid && j <= right) {
        // Lay nua trai truoc khi bang nhau de giu tinh on dinh (stable).
        if (!comp(arr[j], arr[i])) {
            aux[k++] = arr[i++];
        } else {
            aux[k++] = arr[j++];
        }
    }
    while (i <= mid) aux[k++] = arr[i++];
    while (j <= right) aux[k++] = arr[j++];
    for (int p = left; p <= right; ++p) arr[p] = aux[p];
}

// Merge Sort tu cai cho MC2(a) va YCDX2: O(s log s) moi truong hop, cap phat aux 1 lan.
template <typename T, typename Compare>
void mergeSort(std::vector<T>& arr, Compare comp) {
    if (arr.size() <= 1) return;
    std::vector<T> aux(arr.size());
    mergeSortStep(arr, aux, 0, static_cast<int>(arr.size()) - 1, comp);
}

// Tim nhi phan bien trai: vi tri dau tien co phan tu >= key (nua khoang [lo, hi)).
template <typename T, typename Key, typename LessElemKey>
std::size_t lowerBound(const std::vector<T>& arr, const Key& key, LessElemKey lessElemKey) {
    std::size_t lo = 0, hi = arr.size();
    while (lo < hi) {
        std::size_t mid = lo + (hi - lo) / 2;
        if (lessElemKey(arr[mid], key)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

// Tim nhi phan bien phai: vi tri dau tien co phan tu > key (nua khoang [lo, hi)).
template <typename T, typename Key, typename LessKeyElem>
std::size_t upperBound(const std::vector<T>& arr, const Key& key, LessKeyElem lessKeyElem) {
    std::size_t lo = 0, hi = arr.size();
    while (lo < hi) {
        std::size_t mid = lo + (hi - lo) / 2;
        if (lessKeyElem(key, arr[mid])) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return lo;
}

}  // namespace dsa

#endif  // DSA_ALGORITHMS_H
