#include <iostream>
#include <list>
#include <type_traits>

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

		Node(const T& value) : BaseNode(), value(value) {}
	};

	template<bool IsConst>
	class BaseIterator
	{
		template<bool>
		friend class BaseIterator;
		friend class list;
	public:
		using pointer_type = std::conditional_t<IsConst, const T*, T*>;
		using reference_type = std::conditional_t<IsConst, const T&, T&>;
		using value_type = T;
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

		reference_type operator*() const
		{
			return static_cast<node_pointer>(ptr)->value;
		}

		pointer_type operator->() const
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
	size_t sz;
public:
	using iterator = BaseIterator<false>;
	using const_iterator = BaseIterator<true>;

	list() : sz(0) {}
	
	list(const list<T>& other) : sz(0) 
	{
		for (auto it = other.begin(); it != other.end(); ++it)
			push_back(*it);
	}
	
	~list()
	{
		clear();
	}
	
	bool empty() const
	{
		return sz == 0 ? true : false; 
	}

	size_t size() const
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

	void pop_back()
	{
		if (empty())
			return;

		BaseNode* elemToRemove = fakeNode.prev;
		fakeNode.prev = elemToRemove->prev;
		elemToRemove->prev->next = &fakeNode;
		
		delete elemToRemove;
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

	/* void splice(
			const_iterator pos, 
			const list<T>& source, 
			const_iterator first,
			const_iterator last
			)
	{
		for (auto it = first; it != last; ++it)
		{
			BaseNode* new_node = it.ptr;
			new_node->prev = pos.ptr->prev;
			new_node->next = it.ptr->next;
			pos.ptr.prev = new_node;
		}
	}*/ 

	T& front()
	{
		return fakeNode.next->value;
	}

	T& back()
	{
		return fakeNode.prev->value;
	}

	const T& front() const
	{
		return fakeNode.next->value;
	}

	const T& back() const
	{
		return fakeNode.prev->value;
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

	iterator insert(const_iterator pos, const T& value)
	{
		Node* new_val = new Node(value);
		BaseNode* prev = pos.ptr->prev;
		new_val->prev = prev;
		new_val->next = pos.ptr;
		pos.ptr->prev = new_val;
		prev->next = new_val;
		++sz;
		return iterator(new_val);
	}

	iterator erase(const_iterator pos)
	{
		BaseNode* prev = pos.ptr->prev;
		BaseNode* next = pos.ptr->next;

		prev->next = next;
		next->prev = prev;

		delete pos.ptr;
		--sz;
		return iterator(next);
	}

	list<T>& operator=(const list<T>& other)
	{
		if (this == &other)
			return *this;
	
		if (!empty())
			clear();

		for (auto it = other.begin(); it != other.end(); ++it)
			push_back(*it);

		return *this;
	}

	void resize(size_t count)
	{
		if (count == sz)
			return;

		if (count < sz)
		{
			while (sz > count)
				pop_back();
		}

		while (count > sz)
			push_back(T());
	}

	void swap(list<T>& other)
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
			
			size_t temp = sz; 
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

		size_t temp = sz;
		sz = other.sz;
		other.sz = temp;
	}

	void assign(size_t count, const T& value)
	{
		clear();

		for (size_t i = 0; i < count; ++i)
			push_back(value);
	}

	void assign(const_iterator first, const_iterator last)
	{
		if (first == fakeNode.next)
			return;

		clear();

		for (auto it = first; it != last; ++it)
			push_back(*it);
	}
};

int main()
{
	std::list<char> l2 ={ 'a', 'b', 'c', 'd', 'e' };
	l2.assign(3, 'f');

	/* for (auto& x : l2)
		std::cout << x << "\n";*/

	list<int> l;
	l.push_back(10);
	l.push_back(20);
	l.push_back(30);
	l.push_back(40);

	l.assign(2, 15);
	l.assign(l.begin(), l.end());
	
	list<int> l3;
	l3.push_back(50);
	l3.push_back(60);
	l3.push_back(70);
	l.assign(l3.begin(), l3.end());

	/*const std::string extra(6, 'b');
	l.assign(extra.begin(), extra.end());*/

	for (auto it = l.begin(); it != l.end(); ++it)
		std::cout << *it << "\n";

	/* std::cout << "\n\n";

	for (auto it = l3.begin(); it != l3.end(); ++it)
		std::cout << *it << "\n";*/


}
