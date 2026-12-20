#ifndef DSA_TRIE_H
#define DSA_TRIE_H

#include <string>
#include <vector>

#include "dsa/HashTable.h"

namespace dsa {

// Cay tien to Trie canh thua (luu mang canh nho sap theo ASCII) kem subtree_count o moi nut.
// Dung cho YCDX4 (idTrie va nameTrie) de dem so mon khop trong O(|p|) va lay toi da K mon.
class PrefixTrie {
public:
    struct Edge {
        unsigned char ch = 0;
        int child = -1;
    };

    struct TrieNode {
        std::vector<Edge> children;          // luon sap tang dan theo ASCII
        std::vector<std::string> courseIds;  // danh sach ma mon ket thuc tai nut (tang dan ASCII)
        int subtree_count = 0;               // tong so mon trong cay con tai nut nay
    };

    PrefixTrie() { nodes_.emplace_back(); }

    void clear() {
        nodes_.clear();
        nodes_.emplace_back();
    }

    // Chen cap (chuoi da chuan hoa, ma hoc phan) vao Trie.
    bool insert(const std::string& key, const std::string& courseId) {
        if (key.empty() || courseId.empty()) return false;

        // Tranh chen trung (key, courseId) lam sai subtree_count.
        int endNode = findNode(key);
        if (endNode != -1) {
            for (const auto& id : nodes_[endNode].courseIds) {
                if (id == courseId) return false;
            }
        }

        int cur = 0;
        ++nodes_[cur].subtree_count;
        for (unsigned char c : key) {
            cur = findOrCreateChild(cur, c);
            ++nodes_[cur].subtree_count;
        }

        auto& ids = nodes_[cur].courseIds;
        std::size_t pos = 0;
        while (pos < ids.size() && ids[pos] < courseId) ++pos;
        ids.insert(ids.begin() + static_cast<std::ptrdiff_t>(pos), courseId);
        return true;
    }

    // Dem so hoc phan khop tien to trong O(|prefix|).
    int countPrefix(const std::string& prefix) const {
        int u = findNode(prefix);
        return (u == -1) ? 0 : nodes_[u].subtree_count;
    }

    // Lay toi da `limit` ma mon theo thu tu ASCII, bo qua cac ma co trong `excludeIds`.
    void collectPrefix(const std::string& prefix, int limit, std::vector<std::string>& out,
                       const HashTable<bool>* excludeIds = nullptr) const {
        int u = findNode(prefix);
        if (u != -1 && limit > 0) dfs(u, limit, out, excludeIds);
    }

    // Lay toan bo ma mon khop tien to (dung tren tap nho hon de tinh phan giao EC35).
    void collectAllPrefix(const std::string& prefix, std::vector<std::string>& out) const {
        int u = findNode(prefix);
        if (u != -1) dfs(u, -1, out, nullptr);
    }

private:
    int findChild(int u, unsigned char c) const {
        for (const auto& e : nodes_[u].children) {
            if (e.ch == c) return e.child;
            if (e.ch > c) break;
        }
        return -1;
    }

    int findOrCreateChild(int u, unsigned char c) {
        auto& edges = nodes_[u].children;
        std::size_t pos = 0;
        while (pos < edges.size() && edges[pos].ch < c) ++pos;
        if (pos < edges.size() && edges[pos].ch == c) return edges[pos].child;

        int newNode = static_cast<int>(nodes_.size());
        nodes_.emplace_back();
        nodes_[u].children.insert(nodes_[u].children.begin() + static_cast<std::ptrdiff_t>(pos),
                                  Edge{c, newNode});
        return newNode;
    }

    int findNode(const std::string& prefix) const {
        int cur = 0;
        for (unsigned char c : prefix) {
            cur = findChild(cur, c);
            if (cur == -1) return -1;
        }
        return cur;
    }

    void dfs(int u, int limit, std::vector<std::string>& out,
             const HashTable<bool>* excludeIds) const {
        if (limit > 0 && static_cast<int>(out.size()) >= limit) return;
        for (const auto& id : nodes_[u].courseIds) {
            if (excludeIds && excludeIds->contains(id)) continue;
            out.push_back(id);
            if (limit > 0 && static_cast<int>(out.size()) >= limit) return;
        }
        for (const auto& e : nodes_[u].children) {
            dfs(e.child, limit, out, excludeIds);
            if (limit > 0 && static_cast<int>(out.size()) >= limit) return;
        }
    }

    std::vector<TrieNode> nodes_;
};

}  // namespace dsa

#endif  // DSA_TRIE_H
