#ifndef UNORDERED_MAP
#define UNORDERED_MAP

#include <iostream>
#include <exception>
#include <utility>
#include <iterator>
#include <functional>

template <class V, class T>
struct Node {
    V key;
    T value;
    Node<V, T>* next = nullptr;
    Node() = default;
    Node(V key, T value) : key(key), value(value), next(nullptr) {}
};

template <class V, class T, class H = std::hash<V> >
class UnorderedMap
{
    Node<V, T>** _table = nullptr;
    size_t _capacity = 0;
    size_t _size = 0;
    float  _max_load_factor = 1.0f;
    H _hashler {};

    size_t hash(V key) const {
        return _hashler(key) % _capacity;
    }

    void rehash_impl(size_t new_capacity) {
        if (new_capacity < 1) new_capacity = 1;
        Node<V, T>** new_table = new Node<V, T>*[new_capacity]();
        Node<V, T>** old_table = _table;
        size_t old_capacity = _capacity;
        _table = new_table;
        _capacity = new_capacity;

        for (size_t i = 0; i < old_capacity; ++i) {
            Node<V, T>* node = old_table[i];
            while (node) {
                Node<V, T>* next = node->next;
                size_t idx = hash(node->key);
                node->next = _table[idx];
                _table[idx] = node;
                node = next;
            }
        }
        delete[] old_table;
    }

    void ensure_capacity() {
        if (_capacity == 0) { rehash_impl(8); return; }
        if (static_cast<float>(_size + 1) > _max_load_factor * _capacity)
            rehash_impl(_capacity * 2);
    }

public:

    class iterator {
        friend class UnorderedMap<V, T>;
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = Node<V, T>;
        using difference_type = std::ptrdiff_t;
        using pointer = Node<V, T>*;
        using reference = Node<V, T>&;
    private:
        Node<V, T>* _node = nullptr;
        size_t _bucket = 0;
        UnorderedMap<V, T>* _map = nullptr;

        void skip_empty() {
            while (_bucket < _map->_capacity && _map->_table[_bucket] == nullptr)
                ++_bucket;
            _node = (_bucket < _map->_capacity) ? _map->_table[_bucket] : nullptr;
        }
    public:
        iterator() = default;
        iterator(UnorderedMap<V, T>* map, size_t bucket, Node<V, T>* node)
            : _node(node), _bucket(bucket), _map(map) {}

        reference operator*() const { return *_node; }
        pointer   operator->() const { return _node; }

        iterator& operator++() {
            if (_node->next) _node = _node->next;
            else { ++_bucket; skip_empty(); }
            return *this;
        }
        iterator operator++(int) { iterator t = *this; ++* this; return t; }

        bool operator==(const iterator& o) const { return _node == o._node; }
        bool operator!=(const iterator& o) const { return _node != o._node; }
    };


    class const_iterator {
        friend class UnorderedMap<V, T>;
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = const Node<V, T>;
        using difference_type = std::ptrdiff_t;
        using pointer = const Node<V, T>*;
        using reference = const Node<V, T>&;
    private:
        const Node<V, T>* _node = nullptr;
        size_t _bucket = 0;
        const UnorderedMap<V, T>* _map = nullptr;

        void skip_empty() {
            while (_bucket < _map->_capacity && _map->_table[_bucket] == nullptr)
                ++_bucket;
            _node = (_bucket < _map->_capacity) ? _map->_table[_bucket] : nullptr;
        }
    public:
        const_iterator() = default;
        const_iterator(const UnorderedMap<V, T>* map, size_t bucket, const Node<V, T>* node)
            : _node(node), _bucket(bucket), _map(map) {}

        reference operator*() const { return *_node; }
        pointer   operator->() const { return _node; }

        const_iterator& operator++() {
            if (_node->next) _node = _node->next;
            else { ++_bucket; skip_empty(); }
            return *this;
        }
        const_iterator operator++(int) { const_iterator t = *this; ++* this; return t; }

        bool operator==(const const_iterator& o) const { return _node == o._node; }
        bool operator!=(const const_iterator& o) const { return _node != o._node; }
    };
    UnorderedMap(size_t capacity = 8) {
        _capacity = capacity > 0 ? capacity : 8;
        _table = new Node<V, T>*[_capacity]();
    }

    UnorderedMap(const UnorderedMap<V, T>& other)
        : _capacity(other._capacity), _size(0), _max_load_factor(other._max_load_factor)
    {
        _table = new Node<V, T>*[_capacity]();
        for (size_t i = 0; i < _capacity; ++i) {
            Node<V, T>* tail = nullptr;
            for (Node<V, T>* src = other._table[i]; src; src = src->next) {
                Node<V, T>* copy = new Node<V, T>(src->key, src->value);
                if (tail) tail->next = copy;
                else      _table[i] = copy;
                tail = copy;
                ++_size;
            }
        }
    }

    UnorderedMap<V, T>& operator=(const UnorderedMap<V, T>& other) {
        if (this != &other) {
            UnorderedMap<V, T> tmp(other);
            std::swap(_table, tmp._table);
            std::swap(_capacity, tmp._capacity);
            std::swap(_size, tmp._size);
            std::swap(_max_load_factor, tmp._max_load_factor);
        }
        return *this;
    }

    ~UnorderedMap() { clear(); delete[] _table; }

    iterator begin() {
        size_t b = 0;
        while (b < _capacity && _table[b] == nullptr) ++b;
        return iterator(this, b, b < _capacity ? _table[b] : nullptr);
    }
    iterator end() { return iterator(this, _capacity, nullptr); }
    const_iterator begin() const {
        size_t b = 0;
        while (b < _capacity && _table[b] == nullptr) ++b;
        return const_iterator(this, b, b < _capacity ? _table[b] : nullptr);
    }
    const_iterator end() const { return const_iterator(this, _capacity, nullptr); }
    const_iterator cbegin() const { return begin(); }
    const_iterator cend()   const { return end(); }

    void print() const {
        for (auto it = begin(); it != end(); ++it)
            std::cout << "{" << it->key << " : " << it->value << "} ";
        std::cout << "\n";
    }

    std::pair<iterator, bool> insert(const V& key, const T& value) {
        size_t idx = hash(key);
        for (Node<V, T>* it = _table[idx]; it; it = it->next)
            if (it->key == key)
                return { iterator(this, idx, it), false };

        ensure_capacity();
        idx = hash(key);

        Node<V, T>* node = new Node<V, T>(key, value);
        node->next = _table[idx];
        _table[idx] = node;
        ++_size;
        return { iterator(this, idx, node), true };
    }

    iterator insert_or_assign(const V& key, const T& value) {
        size_t idx = hash(key);
        for (Node<V, T>* it = _table[idx]; it; it = it->next) {
            if (it->key == key) {
                it->value = value;
                return iterator(this, idx, it); 
            }
        }

        ensure_capacity();
        idx = hash(key);

        Node<V, T>* node = new Node<V, T>(key, value);
        node->next = _table[idx];
        _table[idx] = node;
        ++_size;
        return iterator(this, idx, node);
    }

    T& operator[](const V& key) {
        size_t idx = hash(key);
        for (Node<V, T>* it = _table[idx]; it; it = it->next)
            if (it->key == key) return it->value;

        ensure_capacity();
        idx = hash(key);
        Node<V, T>* node = new Node<V, T>(key, T());
        node->next = _table[idx];
        _table[idx] = node;
        ++_size;
        return node->value;
    }

    iterator find(const V& key) {
        size_t idx = hash(key);
        for (Node<V, T>* it = _table[idx]; it; it = it->next)
            if (it->key == key) return iterator(this, idx, it);
        return end();
    }
    const_iterator find(const V& key) const {
        size_t idx = hash(key);
        for (Node<V, T>* it = _table[idx]; it; it = it->next)
            if (it->key == key) return const_iterator(this, idx, it);
        return end();
    }

    bool contains_key(const V& key) const { return find(key) != end(); }

    bool contains(const T& value) const {
        for (size_t i = 0; i < _capacity; ++i)
            for (const Node<V, T>* it = _table[i]; it; it = it->next)
                if (it->value == value) return true;
        return false;
    }

    bool erase(const V& key) {
        size_t idx = hash(key);
        Node<V, T>* prev = nullptr;
        Node<V, T>* cur = _table[idx];
        while (cur && cur->key != key) { prev = cur; cur = cur->next; }
        if (!cur) return false;

        if (prev) prev->next = cur->next;
        else      _table[idx] = cur->next;
        delete cur;
        --_size;
        return true;
    }

    iterator erase(iterator pos) {
        if (pos._node == nullptr) return end();
        size_t idx = pos._bucket;
        Node<V, T>* target = pos._node;
        Node<V, T>* prev = nullptr;
        Node<V, T>* cur = _table[idx];
        while (cur && cur != target) { prev = cur; cur = cur->next; }
        if (!cur) return end();

        iterator next = pos;
        ++next;

        if (prev) prev->next = cur->next;
        else      _table[idx] = cur->next;
        delete cur;
        --_size;
        return next;
    }

    void clear() {
        for (size_t i = 0; i < _capacity; ++i) {
            Node<V, T>* head = _table[i];
            while (head) { Node<V, T>* n = head->next; delete head; head = n; }
            _table[i] = nullptr;
        }
        _size = 0;
    }

    void   rehash(size_t new_capacity) { rehash_impl(new_capacity); }
    size_t size()     const { return _size; }
    size_t capacity() const { return _capacity; }
    bool   empty()    const { return _size == 0; }
    float  load_factor() const {
        return _capacity ? static_cast<float>(_size) / _capacity : 0.f;
    }
    float  max_load_factor() const { return _max_load_factor; }
    void   max_load_factor(float mlf) { _max_load_factor = mlf; }
};

#endif
