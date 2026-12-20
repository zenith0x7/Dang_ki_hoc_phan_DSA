#ifndef DSA_WAITLIST_H
#define DSA_WAITLIST_H

#include <cstdint>
#include <string>
#include <vector>

#include "dsa/HashTable.h"

namespace dsa {

struct WaitListEntry {
    std::string student_id;
    int64_t seq_no = 0;
    std::string timestamp;
};

// Hang cho moi lop: Danh sach lien ket doi dat trong mang pool (dung chi so, -1 la rong)
// ket hop bang bam cuc bo (student_id -> chi so o trong pool).
// - Them cuoi (wlPushBack), lay dau (wlPopFront), rut giua (wlRemove): O(1) trung binh.
// - Xem hang (wlRank): O(r) bang cach di nguoc prev ve dau hang.
class Waitlist {
public:
    struct WaitNode {
        WaitListEntry entry;
        int prev = -1;
        int next = -1;
        bool active = false;
    };

    int size() const { return count_; }
    bool empty() const { return count_ == 0; }

    void clear() {
        pool_.clear();
        freeSlots_.clear();
        posIndex_.clear();
        head_ = tail_ = -1;
        count_ = 0;
    }

    void reserve(std::size_t expected) {
        pool_.reserve(expected);
        posIndex_.reserve(expected);
    }

    bool wlContains(const std::string& studentId) const { return posIndex_.contains(studentId); }

    const WaitListEntry* wlFind(const std::string& studentId) const {
        const int* idx = posIndex_.find(studentId);
        return idx ? &pool_[*idx].entry : nullptr;
    }

    // Them sinh vien vao cuoi hang cho (O(1) trung binh).
    bool wlPushBack(const std::string& studentId, int64_t seqNo, const std::string& timestamp) {
        if (posIndex_.contains(studentId)) return false;

        int idx = allocNode({studentId, seqNo, timestamp});
        if (tail_ == -1) {
            head_ = tail_ = idx;
        } else {
            pool_[idx].prev = tail_;
            pool_[tail_].next = idx;
            tail_ = idx;
        }
        posIndex_.insertOrAssign(studentId, idx);
        ++count_;
        return true;
    }

    // Lay sinh vien vao cho som nhat o dau hang cho MC2(b) (O(1) trung binh).
    bool wlPopFront(WaitListEntry& out) {
        if (head_ == -1) return false;
        out = pool_[head_].entry;
        wlUnlink(head_);
        return true;
    }

    // Rut sinh vien o vi tri bat ky theo student_id cho YCDX3 va YCDX5 (O(1) trung binh).
    bool wlRemove(const std::string& studentId, WaitListEntry* out = nullptr) {
        int* idx = posIndex_.find(studentId);
        if (!idx) return false;
        if (out) *out = pool_[*idx].entry;
        wlUnlink(*idx);
        return true;
    }

    // Tinh hang dong 1-based bang cach di nguoc prev tu nut sinh vien ve head (O(r)).
    int wlRank(const std::string& studentId) const {
        const int* idx = posIndex_.find(studentId);
        if (!idx) return 0;
        int rank = 1;
        for (int cur = pool_[*idx].prev; cur != -1; cur = pool_[cur].prev) {
            ++rank;
        }
        return rank;
    }

    std::vector<WaitListEntry> wlToVector() const {
        std::vector<WaitListEntry> res;
        res.reserve(count_);
        for (int cur = head_; cur != -1; cur = pool_[cur].next) {
            res.push_back(pool_[cur].entry);
        }
        return res;
    }

    // Kiem tra bat bien danh sach lien ket doi, seq_no tang dan va do khop voi bang bam.
    bool wlCheck(std::string* errOut = nullptr) const {
        auto fail = [&](const std::string& msg) {
            if (errOut) *errOut = msg;
            return false;
        };
        if (count_ == 0) {
            return (head_ == -1 && tail_ == -1 && posIndex_.empty())
                       ? true
                       : fail("Hang rong nhung head/tail/index chua rong");
        }
        if (pool_[head_].prev != -1 || pool_[tail_].next != -1) {
            return fail("Lien ket dau/cuoi bi lech");
        }
        int walked = 0, prev = -1;
        int64_t lastSeq = -1;
        for (int cur = head_; cur != -1; cur = pool_[cur].next) {
            if (++walked > count_) return fail("Phat hien vong lap");
            const WaitNode& node = pool_[cur];
            if (!node.active || node.prev != prev) return fail("Lien ket prev/active sai");
            if (walked > 1 && node.entry.seq_no <= lastSeq) return fail("seq_no khong tang dan");
            const int* mapped = posIndex_.find(node.entry.student_id);
            if (!mapped || *mapped != cur) return fail("Bang bam lech voi danh sach");
            lastSeq = node.entry.seq_no;
            prev = cur;
        }
        if (walked != count_ || prev != tail_ || static_cast<int>(posIndex_.size()) != count_) {
            return fail("So luong phan tu khong khop");
        }
        return true;
    }

private:
    // Ham go nut dung chung cho ca wlPopFront (MC2b) va wlRemove (YCDX3, YCDX5).
    void wlUnlink(int idx) {
        int p = pool_[idx].prev;
        int n = pool_[idx].next;
        if (p != -1) pool_[p].next = n; else head_ = n;
        if (n != -1) pool_[n].prev = p; else tail_ = p;

        posIndex_.erase(pool_[idx].entry.student_id);
        pool_[idx] = WaitNode{};
        freeSlots_.push_back(idx);
        --count_;
    }

    int allocNode(const WaitListEntry& entry) {
        if (!freeSlots_.empty()) {
            int idx = freeSlots_.back();
            freeSlots_.pop_back();
            pool_[idx] = WaitNode{entry, -1, -1, true};
            return idx;
        }
        pool_.push_back(WaitNode{entry, -1, -1, true});
        return static_cast<int>(pool_.size()) - 1;
    }

    std::vector<WaitNode> pool_;
    std::vector<int> freeSlots_;
    HashTable<int> posIndex_;
    int head_ = -1;
    int tail_ = -1;
    int count_ = 0;
};

}  // namespace dsa

#endif  // DSA_WAITLIST_H
