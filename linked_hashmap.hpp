/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

// only for std::equal_to<T> and std::hash<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
    class Key,
    class T,
    class Hash = std::hash<Key>,
    class Equal = std::equal_to<Key>
> class linked_hashmap {
public:
    typedef pair<const Key, T> value_type;

private:
    struct Node {
        value_type *data;
        Node *prev;
        Node *next;
        Node *hash_next;
        Node *hash_prev;

        Node() : data(nullptr), prev(nullptr), next(nullptr), hash_next(nullptr), hash_prev(nullptr) {}
        Node(const value_type &val, Node *p = nullptr, Node *n = nullptr)
            : data(nullptr), prev(p), next(n), hash_next(nullptr), hash_prev(nullptr) {
            data = new value_type(val);
        }
        Node(const Node &other) : data(nullptr), prev(nullptr), next(nullptr),
            hash_next(nullptr), hash_prev(nullptr) {
            if (other.data) {
                data = new value_type(*(other.data));
            }
        }
        ~Node() {
            delete data;
        }
    };

public:
    class const_iterator;
    class iterator {
    private:
        friend class linked_hashmap;
        friend class const_iterator;
        linked_hashmap *map_ptr;
        Node *node_ptr;
    public:
        using difference_type = std::ptrdiff_t;
        using value_type = typename linked_hashmap::value_type;
        using pointer = value_type*;
        using reference = value_type&;
        using iterator_category = std::output_iterator_tag;

        iterator() : map_ptr(nullptr), node_ptr(nullptr) {}
        iterator(const iterator &other) : map_ptr(other.map_ptr), node_ptr(other.node_ptr) {}
        iterator(linked_hashmap *map, Node *node) : map_ptr(map), node_ptr(node) {}

        iterator operator++(int) {
            if (node_ptr == nullptr) throw invalid_iterator();
            iterator tmp(*this);
            node_ptr = node_ptr->next;
            return tmp;
        }
        iterator & operator++() {
            if (node_ptr == nullptr) throw invalid_iterator();
            node_ptr = node_ptr->next;
            return *this;
        }
        iterator operator--(int) {
            if (node_ptr == nullptr) {
                if (map_ptr == nullptr || map_ptr->list_tail == nullptr) throw invalid_iterator();
                iterator tmp(*this);
                node_ptr = map_ptr->list_tail;
                return tmp;
            }
            if (node_ptr->prev == nullptr) throw invalid_iterator();
            iterator tmp(*this);
            node_ptr = node_ptr->prev;
            return tmp;
        }
        iterator & operator--() {
            if (node_ptr == nullptr) {
                if (map_ptr == nullptr || map_ptr->list_tail == nullptr) throw invalid_iterator();
                node_ptr = map_ptr->list_tail;
                return *this;
            }
            if (node_ptr->prev == nullptr) throw invalid_iterator();
            node_ptr = node_ptr->prev;
            return *this;
        }
        value_type & operator*() const {
            return *(node_ptr->data);
        }
        bool operator==(const iterator &rhs) const {
            return node_ptr == rhs.node_ptr && map_ptr == rhs.map_ptr;
        }
        bool operator==(const const_iterator &rhs) const {
            return node_ptr == rhs.node_ptr && map_ptr == rhs.map_ptr;
        }
        bool operator!=(const iterator &rhs) const {
            return node_ptr != rhs.node_ptr || map_ptr != rhs.map_ptr;
        }
        bool operator!=(const const_iterator &rhs) const {
            return node_ptr != rhs.node_ptr || map_ptr != rhs.map_ptr;
        }
        value_type* operator->() const noexcept {
            return node_ptr->data;
        }
    };

    class const_iterator {
        friend class linked_hashmap;
        friend class iterator;
    private:
        const linked_hashmap *map_ptr;
        const Node *node_ptr;
    public:
        using difference_type = std::ptrdiff_t;
        using value_type = typename linked_hashmap::value_type;
        using pointer = value_type*;
        using reference = value_type&;
        using iterator_category = std::output_iterator_tag;

        const_iterator() : map_ptr(nullptr), node_ptr(nullptr) {}
        const_iterator(const const_iterator &other) : map_ptr(other.map_ptr), node_ptr(other.node_ptr) {}
        const_iterator(const iterator &other) : map_ptr(other.map_ptr), node_ptr(other.node_ptr) {}
        const_iterator(const linked_hashmap *map, const Node *node) : map_ptr(map), node_ptr(node) {}

        const_iterator operator++(int) {
            if (node_ptr == nullptr) throw invalid_iterator();
            const_iterator tmp(*this);
            node_ptr = node_ptr->next;
            return tmp;
        }
        const_iterator & operator++() {
            if (node_ptr == nullptr) throw invalid_iterator();
            node_ptr = node_ptr->next;
            return *this;
        }
        const_iterator operator--(int) {
            if (node_ptr == nullptr) {
                if (map_ptr == nullptr || map_ptr->list_tail == nullptr) throw invalid_iterator();
                const_iterator tmp(*this);
                node_ptr = map_ptr->list_tail;
                return tmp;
            }
            if (node_ptr->prev == nullptr) throw invalid_iterator();
            const_iterator tmp(*this);
            node_ptr = node_ptr->prev;
            return tmp;
        }
        const_iterator & operator--() {
            if (node_ptr == nullptr) {
                if (map_ptr == nullptr || map_ptr->list_tail == nullptr) throw invalid_iterator();
                node_ptr = map_ptr->list_tail;
                return *this;
            }
            if (node_ptr->prev == nullptr) throw invalid_iterator();
            node_ptr = node_ptr->prev;
            return *this;
        }
        const value_type & operator*() const {
            return *(node_ptr->data);
        }
        bool operator==(const iterator &rhs) const {
            return node_ptr == rhs.node_ptr && map_ptr == rhs.map_ptr;
        }
        bool operator==(const const_iterator &rhs) const {
            return node_ptr == rhs.node_ptr && map_ptr == rhs.map_ptr;
        }
        bool operator!=(const iterator &rhs) const {
            return node_ptr != rhs.node_ptr || map_ptr != rhs.map_ptr;
        }
        bool operator!=(const const_iterator &rhs) const {
            return node_ptr != rhs.node_ptr || map_ptr != rhs.map_ptr;
        }
        const value_type* operator->() const noexcept {
            return node_ptr->data;
        }
    };

private:
    static const size_t DEFAULT_CAPACITY = 16;
    static constexpr double LOAD_FACTOR = 1.0;

    struct BucketNode {
        Node *head;
        BucketNode() : head(nullptr) {}
    };

    BucketNode *buckets;
    size_t bucket_count;
    size_t element_count;
    Hash hasher;
    Equal equal;

    Node *list_head;
    Node *list_tail;

    size_t get_bucket_index(const Key &key) const {
        return hasher(key) & (bucket_count - 1);
    }

    void rehash() {
        size_t new_capacity = bucket_count * 2;
        BucketNode *new_buckets = new BucketNode[new_capacity]();

        Node *cur = list_head;
        while (cur) {
            size_t idx = hasher(cur->data->first) & (new_capacity - 1);
            cur->hash_next = new_buckets[idx].head;
            cur->hash_prev = nullptr;
            if (new_buckets[idx].head) {
                new_buckets[idx].head->hash_prev = cur;
            }
            new_buckets[idx].head = cur;
            cur = cur->next;
        }

        delete[] buckets;
        buckets = new_buckets;
        bucket_count = new_capacity;
    }

public:
    linked_hashmap() : bucket_count(DEFAULT_CAPACITY), element_count(0),
        list_head(nullptr), list_tail(nullptr) {
        buckets = new BucketNode[bucket_count]();
    }

    linked_hashmap(const linked_hashmap &other) : bucket_count(other.bucket_count),
        element_count(0), list_head(nullptr), list_tail(nullptr) {
        buckets = new BucketNode[bucket_count]();
        Node *cur = other.list_head;
        while (cur) {
            insert(*(cur->data));
            cur = cur->next;
        }
    }

    linked_hashmap & operator=(const linked_hashmap &other) {
        if (this == &other) return *this;
        clear();
        delete[] buckets;
        bucket_count = other.bucket_count;
        buckets = new BucketNode[bucket_count]();
        Node *cur = other.list_head;
        while (cur) {
            insert(*(cur->data));
            cur = cur->next;
        }
        return *this;
    }

    ~linked_hashmap() {
        clear();
        delete[] buckets;
    }

    T & at(const Key &key) {
        size_t idx = get_bucket_index(key);
        Node *cur = buckets[idx].head;
        while (cur) {
            if (equal(cur->data->first, key)) {
                return cur->data->second;
            }
            cur = cur->hash_next;
        }
        throw index_out_of_bound();
    }

    const T & at(const Key &key) const {
        size_t idx = get_bucket_index(key);
        Node *cur = buckets[idx].head;
        while (cur) {
            if (equal(cur->data->first, key)) {
                return cur->data->second;
            }
            cur = cur->hash_next;
        }
        throw index_out_of_bound();
    }

    T & operator[](const Key &key) {
        size_t idx = get_bucket_index(key);
        Node *cur = buckets[idx].head;
        while (cur) {
            if (equal(cur->data->first, key)) {
                return cur->data->second;
            }
            cur = cur->hash_next;
        }
        value_type val(key, T());
        pair<iterator, bool> result = insert(val);
        return result.first.node_ptr->data->second;
    }

    const T & operator[](const Key &key) const {
        return at(key);
    }

    iterator begin() {
        return iterator(this, list_head);
    }

    const_iterator cbegin() const {
        return const_iterator(this, list_head);
    }

    iterator end() {
        return iterator(this, nullptr);
    }

    const_iterator cend() const {
        return const_iterator(this, nullptr);
    }

    bool empty() const {
        return element_count == 0;
    }

    size_t size() const {
        return element_count;
    }

    void clear() {
        Node *cur = list_head;
        while (cur) {
            Node *next = cur->next;
            delete cur;
            cur = next;
        }
        list_head = nullptr;
        list_tail = nullptr;
        element_count = 0;
        for (size_t i = 0; i < bucket_count; ++i) {
            buckets[i].head = nullptr;
        }
    }

    pair<iterator, bool> insert(const value_type &value) {
        size_t idx = get_bucket_index(value.first);
        Node *cur = buckets[idx].head;
        while (cur) {
            if (equal(cur->data->first, value.first)) {
                return pair<iterator, bool>(iterator(this, cur), false);
            }
            cur = cur->hash_next;
        }

        if (element_count + 1 > bucket_count * LOAD_FACTOR) {
            rehash();
            idx = get_bucket_index(value.first);
        }

        Node *new_node = new Node(value, list_tail, nullptr);

        if (list_tail) {
            list_tail->next = new_node;
        } else {
            list_head = new_node;
        }
        list_tail = new_node;

        new_node->hash_next = buckets[idx].head;
        new_node->hash_prev = nullptr;
        if (buckets[idx].head) {
            buckets[idx].head->hash_prev = new_node;
        }
        buckets[idx].head = new_node;

        element_count++;
        return pair<iterator, bool>(iterator(this, new_node), true);
    }

    void erase(iterator pos) {
        if (pos.node_ptr == nullptr || pos.map_ptr != this) {
            throw invalid_iterator();
        }

        Node *node = pos.node_ptr;

        if (node->prev) {
            node->prev->next = node->next;
        } else {
            list_head = node->next;
        }
        if (node->next) {
            node->next->prev = node->prev;
        } else {
            list_tail = node->prev;
        }

        size_t idx = get_bucket_index(node->data->first);
        if (node->hash_prev) {
            node->hash_prev->hash_next = node->hash_next;
        } else {
            buckets[idx].head = node->hash_next;
        }
        if (node->hash_next) {
            node->hash_next->hash_prev = node->hash_prev;
        }

        delete node;
        element_count--;
    }

    size_t count(const Key &key) const {
        size_t idx = get_bucket_index(key);
        Node *cur = buckets[idx].head;
        while (cur) {
            if (equal(cur->data->first, key)) {
                return 1;
            }
            cur = cur->hash_next;
        }
        return 0;
    }

    iterator find(const Key &key) {
        size_t idx = get_bucket_index(key);
        Node *cur = buckets[idx].head;
        while (cur) {
            if (equal(cur->data->first, key)) {
                return iterator(this, cur);
            }
            cur = cur->hash_next;
        }
        return end();
    }

    const_iterator find(const Key &key) const {
        size_t idx = get_bucket_index(key);
        Node *cur = buckets[idx].head;
        while (cur) {
            if (equal(cur->data->first, key)) {
                return const_iterator(this, cur);
            }
            cur = cur->hash_next;
        }
        return cend();
    }
};

}

#endif
