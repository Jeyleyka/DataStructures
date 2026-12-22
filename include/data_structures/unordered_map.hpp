#include <cstddef>
#include <iostream>
#include <pthread.h>
#include <utility>
#include <vector>
#include <tuple>
#include <cassert>
#include <cstddef>

namespace data_structures {
    template<typename Key, typename Value>
    class unordered_map
    {
    private:
        struct BaseNode
        {
            BaseNode* next = nullptr;
            virtual ~BaseNode() = default;
        };

        struct Node : BaseNode
        {
            std::pair<const Key, Value> kv;
            size_t hash;
            Node(const Key& key, size_t hash_, const Value& value) 
                : kv(key, value), hash(hash_) {}
            
            template<typename... Args>
            Node(const Key& key, size_t hash_, Args&&... args) 
                : kv(std::piecewise_construct, 
                    std::forward_as_tuple(key),
                    std::forward_as_tuple(std::forward<Args>(args)...)), 
                hash(hash_) {}
        };

        std::vector<BaseNode*> buckets_;
        size_t size_ = 0;
        float maxLoadFactor_ = 0.0f;

        template<bool IsConst>
        class BaseIterator {
        private:
            template<bool IsOtherConst>
            friend class BaseIterator;

            using base_node_pointer = std::conditional_t<IsConst, const BaseNode*, BaseNode*>;
            using base_vector_pointer = std::conditional_t<IsConst, 
                const std::vector<BaseNode*>*, 
                std::vector<BaseNode*>*>;

            base_node_pointer ptr;
            base_vector_pointer buckets;
            size_t bucket_idx;
        public:
            using value_type = std::pair<const Key, Value>;
            using difference_type = std::ptrdiff_t;
            using pointer_type = std::conditional_t<IsConst, const value_type*, value_type*>;
            using reference_type = std::conditional_t<IsConst, const value_type&, value_type&>;
            using node_pointer = std::conditional_t<IsConst, const Node*, Node*>;

            BaseIterator() = default;

            template<bool IsOtherConst>
            requires (IsConst && !IsOtherConst)
            BaseIterator(const BaseIterator<IsOtherConst>& other)
                : ptr(other.ptr), buckets(other.buckets), bucket_idx(other.bucket_idx) {}

            BaseIterator(base_node_pointer ptr, base_vector_pointer vptr, size_t idx)
                : ptr(ptr), buckets(vptr), bucket_idx(idx) {}

            reference_type operator*() const {
                return static_cast<node_pointer>(ptr)->kv;
            }

            pointer_type operator->() const {
                return &static_cast<node_pointer>(ptr)->kv;
            }

            BaseIterator& operator++() {
                if (!ptr)
                    return *this;

                if (ptr->next) {
                    ptr = ptr->next;
                    return *this; 
                } else {
                    ++bucket_idx;

                    while (bucket_idx < buckets->size()) {
                        if ((*buckets)[bucket_idx]) {
                            ptr = (*buckets)[bucket_idx];
                            return *this;
                        }

                        ++bucket_idx;
                    }

                    ptr = nullptr;
                    return *this;
                }
            }
            
            BaseIterator operator++(int) {
                BaseIterator temp = *this;
                ++(*this);
                return temp;
            }

            template<bool IsOtherConst>
            bool operator==(const BaseIterator<IsOtherConst>& other) const {
                return ptr == other.ptr && buckets == other.buckets;
            }

            template<bool IsOtherConst>
            bool operator!=(const BaseIterator<IsOtherConst>& other) const {
                return !(*this == other);
            }
        };
    private:
        Node* find_node(const Key& key) {
            size_t bucket_idx = bucket_index(key);
            BaseNode* curr = buckets_[bucket_idx];

            while (curr != nullptr) {
                if (static_cast<Node*>(curr)->kv.first == key) {
                    return static_cast<Node*>(curr);
                }

                curr = curr->next;
            }

            return nullptr;
        }

    public:
        using iterator = BaseIterator<false>;
        using const_iterator = BaseIterator<true>;

        unordered_map(size_t bucket_count = 8) 
            : buckets_(std::vector<BaseNode*>(bucket_count, nullptr)),
            size_(0), maxLoadFactor_(1.0f) {}

        ~unordered_map() {
            clear();
        }

        iterator begin() noexcept {
            size_t idx = 0;
            
            while (idx < buckets_.size() && !buckets_[idx]) {
                ++idx;
            }
            
            if (idx == buckets_.size()) {
                return end();
            }

            iterator beg(buckets_[idx], &buckets_, idx);
            return beg;
        }
        
        const_iterator begin() const noexcept {
            size_t idx = 0;
            
            while (idx < buckets_.size() && !buckets_[idx]) {
                ++idx;
            }
            
            if (idx == buckets_.size()) {
                return end();
            }

            const_iterator beg(buckets_[idx], &buckets_, idx);
            return beg;
        }

        const_iterator cbegin() const noexcept {
            return begin();
        }

        iterator end() noexcept {
            iterator it(nullptr, &buckets_, buckets_.size());
            return it;
        }
        
        const_iterator end() const noexcept {
            const_iterator it(nullptr, &buckets_, buckets_.size());
            return it;
        }

        const_iterator cend() const noexcept {
            return end();
        }

        bool contains(const Key& key) {
            return find_node(key) != nullptr;
        }

        void clear() {
            for (auto& bucket : buckets_) {
                BaseNode* current = bucket;
                
                while (current != nullptr) {
                    BaseNode* next = current->next;
                    delete current;
                    current = next;
                }

                bucket = nullptr;
            }

            size_ = 0;
        }

        void rehash(size_t new_bucket_count) {
            if (new_bucket_count <= buckets_.size())
                return;

            std::vector<BaseNode*> newarr(new_bucket_count);

            for (auto& bucket : buckets_) {
                BaseNode* curr = bucket;

                while (curr != nullptr) {
                    BaseNode* next = curr->next;
                    size_t bucket_idx = static_cast<Node*>(curr)->hash % new_bucket_count;

                    curr->next = newarr[bucket_idx];
                    newarr[bucket_idx] = curr;
                    curr = next;
                }
            }

            buckets_ = std::move(newarr);
        }

        float get_max_load_factor() const {
            return maxLoadFactor_;
        }

        void set_max_load_factor(float newVal) {
            maxLoadFactor_ = newVal;
        }

        size_t hash(const Key& key) const {
            return std::hash<Key>{}(key);
        }

        size_t bucket_index(const Key& key) const {
            return hash(key) % buckets_.size();
        }

        bool empty() const {
            return size_ == 0;
        }

        size_t size() const {
            return size_;
        }

        size_t bucket_count() const {
            return buckets_.size();
        }

        std::pair<iterator, bool> insert(const Key& key, const Value& value) {
            size_t hash_ = hash(key);
            size_t bucket_idx = hash_ % buckets_.size();
            BaseNode* curr = buckets_[bucket_idx];

            while(curr != nullptr) {
                auto derived_node = static_cast<Node*>(curr);

                if (derived_node->hash == hash_ && derived_node->kv.first == key) {
                    iterator it(static_cast<BaseNode*>(curr), &buckets_, bucket_idx);
                    return {it, false};
                }

                curr = curr->next;
            }

            if (static_cast<float>(size_ + 1) / buckets_.size() > maxLoadFactor_) {
                rehash(buckets_.size() * 2);
            }

            bucket_idx = hash_ % buckets_.size();
            Node* new_val = new Node(key, hash_, value);
            static_cast<BaseNode*>(new_val)->next = buckets_[bucket_idx];
            buckets_[bucket_idx] = new_val;

            ++size_;
            iterator it(static_cast<BaseNode*>(new_val), &buckets_, bucket_idx);
            return {it, true};
        }

        std::pair<iterator, bool> insert(const std::pair<const Key, Value>& pair) {
            size_t hash_ = hash(pair.first);
            size_t bucket_idx = hash_ % buckets_.size();
            BaseNode* curr = buckets_[bucket_idx];

            while(curr != nullptr) {
                auto derived_node = static_cast<Node*>(curr);

                if (derived_node->hash == hash_ && derived_node->kv.first == pair.first) {
                    iterator it(static_cast<BaseNode*>(curr), &buckets_, bucket_idx);
                    return {it, false};
                }

                curr = curr->next;
            }

            if (static_cast<float>(size_ + 1) / buckets_.size() > maxLoadFactor_) {
                rehash(buckets_.size() * 2);
            }

            bucket_idx = hash_ % buckets_.size();
            Node* new_val = new Node(pair.first, hash_, pair.second);
            static_cast<BaseNode*>(new_val)->next = buckets_[bucket_idx];
            buckets_[bucket_idx] = new_val;

            ++size_;
            iterator it(static_cast<BaseNode*>(new_val), &buckets_, bucket_idx);
            return {it, true};
        }

        std::pair<iterator, bool> insert_or_assign(const Key& key, const Value& value) {
            iterator it = find(key);

            if (it == end()) {
                return insert(key, value);
            } else {
                it->second = value;
            }

            return {it, false};
        }

        
        size_t erase(const Key& key) {
            size_t bucket_idx = bucket_index(key);
            BaseNode* prev = nullptr;
            BaseNode* curr = buckets_[bucket_idx];

            while (curr != nullptr) {
                if (static_cast<Node*>(curr)->kv.first == key) {
                    BaseNode* next = curr->next;

                    if (prev)
                        prev->next = next;
                    else
                        buckets_[bucket_idx] = next;
                    
                    delete curr;
                    --size_;
                    return 1;
                }

                prev = curr;
                curr = curr->next;
            }

            return 0;
        }
        
        iterator erase(iterator pos) {
            if (pos == end())
                return end();

            size_t bucket_idx = bucket_index(pos->first);
            BaseNode* prev = nullptr;
            BaseNode* curr = buckets_[bucket_idx];

            while (curr != nullptr) {
                if (static_cast<Node*>(curr)->kv.first == pos->first) {
                    BaseNode* next = curr->next;
                    iterator it(curr, &buckets_, bucket_idx);

                    if (!next)
                        ++it;
                    else 
                        it = iterator(next, &buckets_, bucket_idx);

                    if (prev)
                        prev->next = next;
                    else
                        buckets_[bucket_idx] = next;

                    delete curr;
                    --size_;
                    return it;
                }

                prev = curr;
                curr = curr->next;
            }

            return end();
        }

        Value& operator[](const Key& key) {
            Node* node = find_node(key);

            if (node) {
                return node->kv.second;
            } else {
                insert(key, Value());
                node = find_node(key);
                return node->kv.second;
            }
        }

        Value& at(const Key& key) {
            Node* node = find_node(key);

            if (node)
                return node->kv.second;
            else
                throw std::out_of_range("unordered_map: key not found");
        }
        
        const Value& at(const Key& key) const {
            Node* node = find_node(key);

            if (node)
                return node->kv.second;
            else
                throw std::out_of_range("unordered_map: key not found");
        }

        iterator find(const Key& key) {
            size_t h = hash(key);
            size_t idx = h % buckets_.size();

            for (BaseNode* node = buckets_[idx]; node != nullptr; node = node->next) {
                Node* curr = static_cast<Node*>(node);
                if (curr->hash == h && curr->kv.first == key) {
                    return iterator(node, &buckets_, idx);
                }
            }

            return end();
        }

        const_iterator find(const Key& key) const {
            size_t h = hash(key);
            size_t idx = h % buckets_.size();

            for (const BaseNode* node = buckets_[idx]; node != nullptr; node = node->next) {
                const Node* curr = static_cast<const Node*>(node);
                if (curr->hash == h && curr->kv.first == key) {
                    return const_iterator(node, &buckets_, idx);
                }
            }

            return cend();
        }

        size_t count(const Key& key) const {
            return find(key) == end() ? 0 : 1;
        }

        std::pair<iterator, iterator> equal_range(const Key& key) {
            iterator first = find(key);

            if (first == end())
                return {end(), end()};

            iterator last = first;
            ++last;

            return {first, last};
        }

        std::pair<const_iterator, const_iterator> equal_range(const Key& key) const {
            const_iterator first = find(key);

            if (first == end())
                return {end(), end()};

            const_iterator last = first;
            ++last;

            return {first, last};
        }
        
        template<typename... Args>
        std::pair<iterator, bool> try_emplace(const Key& key, Args&&... args) {
            iterator it = find(key);
            
            if (it == end()) {
                size_t hash_ = hash(key);
                if (static_cast<float>(size_ + 1) / buckets_.size() > maxLoadFactor_)
                    rehash(buckets_.size() * 2);

                size_t bucket_idx = hash_ % buckets_.size();
                Node* newNode = new Node(key, hash_, std::forward<Args>(args)...);
                static_cast<BaseNode*>(newNode)->next = buckets_[bucket_idx];
                buckets_[bucket_idx] = newNode;
                it = iterator(newNode, &buckets_, bucket_idx);
                ++size_;
                return {it, true};
            }

            return {it, false};
        }
    }; 
}
