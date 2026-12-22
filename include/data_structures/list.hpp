#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>
#include <initializer_list>
#include <utility>
#include <concepts>

namespace data_structures {
    template<typename T>
    class list
    {
    private:
        struct BaseNode
        {
            BaseNode* prev;
            BaseNode* next;
            
            BaseNode() : prev(this), next(this) {}
        };

        struct Node : BaseNode
        {
            T value;

            template<typename... Args>
            Node(Args&&... args) : BaseNode(), value(std::forward<Args>(args)...) {}
        };

        template<bool IsConst>
        class BaseIterator
        {
            template<bool>
            friend class BaseIterator;
            friend class list;
        public:
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = std::conditional_t<IsConst, const T*, T*>;
            using reference = std::conditional_t<IsConst, const T&, T&>;
            using iterator_category = std::bidirectional_iterator_tag;
            using iterator_concept = std::bidirectional_iterator_tag;
            using base_node_pointer 
                = std::conditional_t<IsConst, const BaseNode*, BaseNode*>; 
            using node_pointer 
                = std::conditional_t<IsConst, const Node*, Node*>; 
        private:
            std::conditional_t<IsConst, const BaseNode*, BaseNode*> ptr;
        public:
            BaseIterator(base_node_pointer ptr) : ptr(ptr) {}
            
            template<bool OtherIsConst, 
                typename std::enable_if_t<IsConst && !OtherIsConst, int> = 0>
            BaseIterator(const BaseIterator<OtherIsConst>& other) 
                : ptr(other.ptr) {}

            BaseIterator() : ptr(nullptr) {}

            BaseIterator& operator++()
            {
                ptr = ptr->next;
                return *this;
            }

            BaseIterator operator++(int)
            {
                BaseIterator temp = *this;
                ptr = ptr->next;
                return temp;
            }
            
            BaseIterator& operator--()
            {
                ptr = ptr->prev;
                return *this;
            }

            BaseIterator operator--(int)
            {
                BaseIterator temp = *this;
                ptr = ptr->prev;
                return temp;
            }

            reference operator*() const
            {
                return static_cast<node_pointer>(ptr)->value;
            }

            pointer operator->() const
            {	
                return &static_cast<node_pointer>(ptr)->value;
            }

            bool operator==(const BaseIterator& other) const
            {
                return ptr == other.ptr;
            }
            
            template<bool OtherIsConst>
            bool operator==(const BaseIterator<OtherIsConst>& other) const
            {
                return ptr == other.ptr;
            }

            bool operator !=(const BaseIterator& other) const
            {
                return ptr != other.ptr;
            }
            
            template<bool OtherIsConst>
            bool operator !=(const BaseIterator<OtherIsConst>& other) const
            {
                return ptr != other.ptr;
            }

        };

        BaseNode fakeNode;
        std::size_t sz;
    public:
        using iterator = BaseIterator<false>;
        using const_iterator = BaseIterator<true>;
        using reverse_iterator = std::reverse_iterator<iterator>;
        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

        list() : sz(0) {}
        
        list(const list<T>& other) : sz(0) 
        {
            try {
                for (auto it = other.begin(); it != other.end(); ++it)
                    push_back(*it);
            } catch (...) {
                clear();
                throw;
            }
        }

        list(list<T>&& other) noexcept : sz(other.sz)
        {
            if (other.empty())
                return;

            fakeNode.next = other.fakeNode.next;
            fakeNode.prev = other.fakeNode.prev;
            other.fakeNode.next->prev = &fakeNode;
            other.fakeNode.prev->next = &fakeNode;
            other.fakeNode.next = &other.fakeNode;
            other.fakeNode.prev = &other.fakeNode;
            other.sz = 0;
        }

        list(std::initializer_list<T> init) : sz(0) {
            try {
                for (const auto& c : init)
                    push_back(c);
            } catch (...) {
                clear();
                throw;
            }
        }
        
        ~list()
        {
            clear();
        }
        
        bool empty() const
        {
            return sz == 0; 
        }

        std::size_t size() const
        {
            return sz;
        }

        void clear()
        {
            while (!empty())
                pop_back();
        }

        void push_back(const T& value)
        {
            Node* new_val = new Node(value);
            BaseNode* prev = fakeNode.prev;
                
            new_val->prev = prev;
            new_val->next = &fakeNode;
            prev->next = new_val;
            fakeNode.prev = new_val;
            ++sz;
        }

        void push_back(T&& value)
        {
            Node* new_val = new Node(std::move(value));
            BaseNode* prev = fakeNode.prev;
            
            new_val->prev = prev;
            new_val->next = &fakeNode;
            prev->next = new_val;
            fakeNode.prev = new_val;
            ++sz;
        }

        void push_front(const T& value)
        {
            Node* new_val = new Node(value);
            BaseNode* next = fakeNode.next;

            fakeNode.next = new_val;
            new_val->prev = &fakeNode;
            new_val->next = next;
            next->prev = new_val;
            ++sz;
        }

        void push_front(T&& value)
        {
            Node* new_val = new Node(std::move(value));
            BaseNode* next = fakeNode.next;

            fakeNode.next = new_val;
            new_val->prev = &fakeNode;
            new_val->next = next;
            next->prev = new_val;
            ++sz;
        }

        void pop_back()
        {
            if (empty())
                return;

            BaseNode* elemToRemove = fakeNode.prev;
            fakeNode.prev = elemToRemove->prev;
            elemToRemove->prev->next = &fakeNode;
            
            delete static_cast<Node*>(elemToRemove);
            --sz;
        }

        void pop_front()
        {
            if (empty())
                return;

            Node* elemToRemove = fakeNode.next;
            fakeNode.next = elemToRemove->next;
            elemToRemove->next->prev = &fakeNode;

            delete elemToRemove;
            --sz;
        }

        T& front()
        {
            return static_cast<Node*>(fakeNode.next)->value;
        }

        T& back()
        {
            return static_cast<Node*>(fakeNode.prev)->value;
        }

        const T& front() const
        {
            return static_cast<const Node*>(fakeNode.next)->value;
        }

        const T& back() const
        {
            return static_cast<const Node*>(fakeNode.prev)->value;
        }

        iterator begin()
        {
            return iterator(fakeNode.next);
        }

        iterator end()
        {
            return iterator(&fakeNode);
        }
        
        const_iterator begin() const
        {
            return const_iterator(fakeNode.next);
        }

        const_iterator end() const
        {
            return const_iterator(&fakeNode);
        }

        const_iterator cbegin() const
        {
            return const_iterator(fakeNode.next);
        }

        const_iterator cend() const
        {
            return const_iterator(&fakeNode);
        }

        reverse_iterator rbegin() {
            return reverse_iterator(end());
        }

        const_reverse_iterator rbegin() const {
            return const_reverse_iterator(cend());
        }

        const_reverse_iterator crbegin() const {
            return const_reverse_iterator(cend());
        }

        reverse_iterator rend() {
            return reverse_iterator(begin());
        }

        const_reverse_iterator rend() const {
            return const_reverse_iterator(cbegin());
        }

        const_reverse_iterator crend() const {
            return const_reverse_iterator(cbegin());
        }

        iterator insert(const_iterator pos, const T& value)
        {
            return emplace(pos, value);
        }

        iterator insert(const_iterator pos, T&& value)
        {
            return emplace(pos, std::move(value));
        }

        iterator erase(const_iterator pos)
        {
            BaseNode* prev = pos.ptr->prev;
            BaseNode* next = pos.ptr->next;

            prev->next = next;
            next->prev = prev;

            delete static_cast<Node*>(const_cast<BaseNode*>(pos.ptr));
            --sz;
            return iterator(next);
        }

        iterator erase(const_iterator first, const_iterator last)
        {
            while (first != last)
                first = erase(first);

            return iterator(const_cast<BaseNode*>(last.ptr));
        }

        list<T>& operator=(const list<T>& other)
        {
            if (this == &other)
                return *this;
        
            list<T> temp(other);
            swap(temp);

            return *this;
        }

        list<T>& operator=(list<T>&& other) noexcept
        {
            if (this == &other)
                return *this;

            if (!empty())
                clear();

            if (other.empty())
                return *this;

            sz = other.sz;
            fakeNode.next = other.fakeNode.next;
            fakeNode.prev = other.fakeNode.prev;
            other.fakeNode.next->prev = &fakeNode;
            other.fakeNode.prev->next = &fakeNode;
            other.fakeNode.next = &other.fakeNode;
            other.fakeNode.prev = &other.fakeNode;
            other.sz = 0;

            return *this;
        }

        void resize(std::size_t count)
        {
            if (count == sz)
                return;

            if (count < sz)
            {
                while (sz > count)
                    pop_back();
            }

            while (count > sz)
                emplace_back();
        }

        void resize(std::size_t count, const T& value)
        {
            if (count == sz)
                return;

            if (count < sz) {
                while (count < sz)
                    pop_back();
            } else if (count > sz) {
                while (count > sz)
                    push_back(value);
            }
        }

        void swap(list<T>& other) noexcept
        {
            if (this == &other)
                return;

            bool isEmpty = empty();
            bool isOtherEmpty = other.empty();

            if (isEmpty && isOtherEmpty)
                return;

            BaseNode* fakeNodePrevCopy = fakeNode.prev;
            BaseNode* fakeNodeNextCopy = fakeNode.next;
                    
            fakeNode.next = other.fakeNode.next;
            fakeNode.prev = other.fakeNode.prev;
            other.fakeNode.next->prev = &fakeNode;
            other.fakeNode.prev->next = &fakeNode;
            
            if (isEmpty)
            {
                other.fakeNode.next = &other.fakeNode;
                other.fakeNode.prev = &other.fakeNode;
                
                std::size_t temp = sz; 
                sz = other.sz; 
                other.sz = temp; 
                return;
            }
            
            other.fakeNode.next = fakeNodeNextCopy;
            other.fakeNode.prev = fakeNodePrevCopy;
            fakeNodeNextCopy->prev = &other.fakeNode;
            fakeNodePrevCopy->next = &other.fakeNode;
            
            if (isOtherEmpty)
            {
                fakeNode.next = &fakeNode;
                fakeNode.prev = &fakeNode;
            }

            std::size_t temp = sz;
            sz = other.sz;
            other.sz = temp;
        }

        void assign(std::size_t count, const T& value)
        {
            list<T> tmp;

            for (std::size_t i = 0; i < count; ++i)
                tmp.push_back(value);

            swap(tmp);
        }

        template<std::input_iterator InputIt>
        void assign(InputIt first, InputIt last)
        {
            list<T> temp;

            for (auto it = first; it != last; ++it)
                temp.push_back(*it);

            swap(temp);
        }

        template<typename... Args>
        requires (std::constructible_from<T, Args...>)
        T& emplace_back(Args&&... args) {
            Node* node = new Node(std::forward<Args>(args)...);
            BaseNode* prev = fakeNode.prev;
            node->prev = prev;
            node->next = &fakeNode;
            prev->next = node;
            fakeNode.prev = node;
            ++sz;

            return node->value;
        }

        template<typename... Args>
        requires (std::constructible_from<T, Args...>)
        T& emplace_front(Args&&... args) {
            Node* node = new Node(std::forward<Args>(args)...);
            BaseNode* first = fakeNode.next;
            node->prev = &fakeNode;
            node->next = first;
            first->prev = node;
            fakeNode.next = node;
            ++sz;

            return node->value;
        }

        template<typename... Args>
        requires (std::constructible_from<T, Args...>)
        iterator emplace(const_iterator pos, Args&&... args) {
            Node* node = new Node(std::forward<Args>(args)...);
            BaseNode* prev = pos.ptr->prev;
            node->next = prev->next;
            prev->next->prev = node;
            node->prev = prev;
            prev->next = node;
            ++sz;

            return iterator(node);
        }

        std::size_t remove(const T& value) {
            std::size_t count = 0;
            for (iterator it = begin(); it != end();) {
                if (static_cast<Node*>(it.ptr)->value == value) {
                    it = erase(it);
                    count++;
                } else {
                    it++;
                }
            }

            return count;
        }

        template<typename Predicate>
        std::size_t remove_if(Predicate pred) {
            std::size_t count = 0;

            for (iterator it = begin(); it != end();) {
                if (pred(static_cast<Node*>(it.ptr)->value)) {
                    it = erase(it);
                    count++;
                } else {
                    it++;
                }
            }

            return count;

        }

        std::size_t unique() {
            if (size() < 2)
                return 0;

            std::size_t count = 0;
            iterator it = begin();
            iterator next = it;
            ++next;

            for (;next != end();) {
                if (static_cast<Node*>(it.ptr)->value == 
                    static_cast<Node*>(next.ptr)->value) {
                    next = erase(next);
                    ++count;
                }
                else {
                    it++;
                    next++;
                }
            }

            return count;
        }

        template<typename BinaryPredicate>
        std::size_t unique(BinaryPredicate pred) {
            if (size() < 2)
                return 0;

            std::size_t count = 0;
            iterator it = begin();
            iterator next = it;
            ++next;

            for (;next != end();) {
                if (pred(
                    static_cast<Node*>(it.ptr)->value, 
                    static_cast<Node*>(next.ptr)->value)) {
                    next = erase(next);
                    ++count;
                }
                else {
                    it++;
                    next++;
                }
            }

            return count;
        }

        void reverse() {
            BaseNode* current = &fakeNode;

            do {
                BaseNode* next = current->next;
                std::swap(current->next, current->prev);
                current = next;
            } while (current != &fakeNode);
        }

        void splice(const_iterator pos, list& other) {
            if (this == &other)
                return;

            if (other.empty())
                return;

            iterator begin = other.begin();
            iterator end = other.fakeNode.prev;
            BaseNode* position = const_cast<BaseNode*>(pos.ptr);

            position->prev->next = begin.ptr;
            begin.ptr->prev = position->prev;
            position->prev = end.ptr;
            end.ptr->next = position;
            other.fakeNode.prev = &other.fakeNode;
            other.fakeNode.next = &other.fakeNode;
            sz += other.sz;
            other.sz = 0;
        }

        void splice(const_iterator pos, list& other, const_iterator it) {
            if (this == &other && pos.ptr == it.ptr->next)
                return;

            if (pos == it)
                return;

            if (it == other.end())
                return;

            BaseNode* position = const_cast<BaseNode*>(pos.ptr);
            BaseNode* ptr = const_cast<BaseNode*>(it.ptr);

            ptr->prev->next = ptr->next;
            ptr->next->prev = ptr->prev;
            position->prev->next = ptr;
            ptr->prev = position->prev;
            ptr->next = position;
            position->prev = ptr;

            if (this != &other) {
                sz += 1;
                other.sz -= 1;
            }
        }

        void splice(const_iterator pos, list& other, const_iterator first, const_iterator last) {
            if (first == last)
                return;

            BaseNode* position = const_cast<BaseNode*>(pos.ptr);

            if (position == last.ptr)
                return;

            BaseNode* begin = const_cast<BaseNode*>(first.ptr);
            BaseNode* end = const_cast<BaseNode*>(last.ptr->prev);
            BaseNode* beforeRange = begin->prev;
            BaseNode* afterRange = end->next;
            BaseNode* beforePosition = position->prev;
            std::size_t numOfElem = 0;

            for (auto* current = begin; current != last.ptr; current = current->next) {
                if (this == &other && current == position)
                    return;

                numOfElem++;
            }

            beforePosition->next = begin;
            begin->prev = beforePosition;

            end->next = position;
            position->prev = end;

            beforeRange->next = afterRange;
            afterRange->prev = beforeRange;

            if (this != &other) {
                sz += numOfElem;
                other.sz -= numOfElem;
            }
        }

        void merge(list& other) {
            if (other.empty())
                return;

            if (this == &other)
                return;

            iterator beg = begin(); 
            iterator otherBeg = other.begin();

            for (;beg != end() && otherBeg != other.end();) {
                if (static_cast<Node*>(otherBeg.ptr)->value < static_cast<Node*>(beg.ptr)->value) {
                    iterator next = otherBeg;
                    ++next;
                    splice(beg, other, otherBeg);
                    otherBeg = next;
                }
                else {
                    beg++;
                }
            }

            if (otherBeg != other.end()) {
                splice(end(), other);
            }
        }

        template<typename Compare>
        void merge(list& other, Compare comp) {
            if (other.empty())
                return;

            if (this == &other)
                return;

            iterator beg = begin(); 
            iterator otherBeg = other.begin();

            for (;beg != end() && otherBeg != other.end();) {
                if (comp(static_cast<Node*>(otherBeg.ptr)->value, static_cast<Node*>(beg.ptr)->value)) {
                    iterator next = otherBeg;
                    ++next;
                    splice(beg, other, otherBeg);
                    otherBeg = next;
                }
                else {
                    beg++;
                }
            }

            if (otherBeg != other.end()) {
                splice(end(), other);
            }
        }

        void sort() {
            if (sz < 2)
                return;

            list<T> left;
            list<T> right;

            iterator mid = begin();
            std::advance(mid, sz / 2);

            left.splice(left.begin(), *this, begin(), mid);
            right.splice(right.begin(), *this, mid, end());

            left.sort();
            right.sort();

            left.merge(right);
            splice(begin(), left);
        }

        template<typename Compare>
        void sort(Compare comp) {
            if (sz < 2)
                return;

            list<T> left;
            list<T> right;

            iterator mid = begin();
            std::advance(mid, sz / 2);

            left.splice(left.begin(), *this, begin(), mid);
            right.splice(right.begin(), *this, mid, end());

            left.sort(comp);
            right.sort(comp);

            left.merge(right, comp);
            splice(begin(), left);
        }
    };
}
