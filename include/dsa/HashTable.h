#ifndef DSA_HASHTABLE_H
#define DSA_HASHTABLE_H

#include <cstdint>
#include <string>
#include <vector>

namespace dsa {

// Bang bam tu cai (Separate Chaining + FNV-1a 64-bit).
// Tu dong nhan doi so bucket (rehash) khi he so tai > 0.75.
template <typename Value>
class HashTable {
public:
    struct Entry {
        std::string key;
        Value value;
    };

    explicit HashTable(std::size_t initialBuckets = 16) {
        std::size_t cap = 16;
        while (cap < initialBuckets) cap *= 2;
        buckets_.resize(cap);
    }

    // Ham bam FNV-1a tron deu moi ky tu (tot cho ma chung tien to nhu DASA230179_0x).
    static uint64_t fnv1aHash(const std::string& key) {
        uint64_t h = 14695981039346656037ULL;
        for (unsigned char c : key) {
            h ^= c;
            h *= 1099511628211ULL;
        }
        return h;
    }

    std::size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }

    double loadFactor() const {
        return buckets_.empty() ? 0.0 : static_cast<double>(count_) / buckets_.size();
    }

    void clear() {
        buckets_.assign(16, {});
        count_ = 0;
    }

    void reserve(std::size_t expected) {
        std::size_t need = (expected * 4) / 3 + 1;
        std::size_t cap = buckets_.size();
        while (cap < need) cap *= 2;
        if (cap > buckets_.size()) rehash(cap);
    }

    // Tra cuu O(1) trung binh; tra nullptr neu khong tim thay.
    Value* find(const std::string& key) {
        std::size_t b = bucketOf(key);
        for (auto& e : buckets_[b]) {
            if (e.key == key) return &e.value;
        }
        return nullptr;
    }

    const Value* find(const std::string& key) const {
        std::size_t b = bucketOf(key);
        for (const auto& e : buckets_[b]) {
            if (e.key == key) return &e.value;
        }
        return nullptr;
    }

    bool contains(const std::string& key) const { return find(key) != nullptr; }

    // Chen moi hoac cap nhat gia tri; tra true neu la khoa moi.
    bool insertOrAssign(const std::string& key, const Value& value) {
        if ((count_ + 1) * 4 > buckets_.size() * 3) {
            rehash(buckets_.size() * 2);
        }
        std::size_t b = bucketOf(key);
        for (auto& e : buckets_[b]) {
            if (e.key == key) {
                e.value = value;
                return false;
            }
        }
        buckets_[b].push_back({key, value});
        ++count_;
        return true;
    }

    // Xoa khoa O(1) trung binh.
    bool erase(const std::string& key) {
        std::size_t b = bucketOf(key);
        auto& chain = buckets_[b];
        for (std::size_t i = 0; i < chain.size(); ++i) {
            if (chain[i].key == key) {
                chain[i] = chain.back();  // Doi phan tu cuoi len de xoa O(1)
                chain.pop_back();
                --count_;
                return true;
            }
        }
        return false;
    }

private:
    std::size_t bucketOf(const std::string& key) const {
        return static_cast<std::size_t>(fnv1aHash(key) % buckets_.size());
    }

    void rehash(std::size_t newCap) {
        std::vector<std::vector<Entry>> next(newCap);
        for (const auto& chain : buckets_) {
            for (const auto& e : chain) {
                std::size_t b = static_cast<std::size_t>(fnv1aHash(e.key) % newCap);
                next[b].push_back(e);
            }
        }
        buckets_.swap(next);
    }

    std::vector<std::vector<Entry>> buckets_;
    std::size_t count_ = 0;
};

}  // namespace dsa

#endif  // DSA_HASHTABLE_H
