#include <concepts>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <type_traits>

namespace data_structures {
    template<typename T>
    struct enable_shared_from_this;

    struct BaseControlBlock
    {
        size_t shared_count = 0;
        size_t weak_count = 0;
        
        virtual ~BaseControlBlock() = default;
        virtual void destroy(void* ptr) const = 0;
        virtual void dispose(void* ptr) const = 0;
    };

    template<typename T>
    class shared_ptr
    {
    private:
        T* ptr;

        template<typename U>
        friend class shared_ptr;

        
        template<typename U, typename Deleter>
        struct ControlBlockRegular : BaseControlBlock
        {
            Deleter del;
            
            ControlBlockRegular() = default;
            
            template<typename D>
            ControlBlockRegular(D&& del) 
                : del(std::forward<D>(del)) {}

            void destroy(void* ptr) const override
            {
                del(static_cast<U*>(ptr));
            }

            void dispose(void* ptr) const override
            {
                delete this;
            }
        };

        template<typename U, typename Alloc>
        struct ControlBlockMakeShared : BaseControlBlock
        {
            U value;
            Alloc alloc; 

            template<typename... UU>
            ControlBlockMakeShared(Alloc alloc, UU&&... args)
                : alloc(alloc), value(std::forward<UU>(args)...) {}
        
            void destroy(void* ptr) const override
            {
                Alloc copy = alloc;
                std::allocator_traits<Alloc>::destroy(copy, &value);
            }

            void dispose(void* ptr) const override
            {
                using ControlBlock = ControlBlockMakeShared<U, Alloc>;
                using ControlBlockAllocator = 
                    typename std::allocator_traits<Alloc>::
                        template rebind_alloc<ControlBlock>;

                ControlBlockAllocator copy = alloc;

                std::allocator_traits<ControlBlockAllocator>::destroy(
                        copy,
                        static_cast<ControlBlock*>(ptr)
                    );
                std::allocator_traits<ControlBlockAllocator>::deallocate(
                        copy,
                        static_cast<ControlBlock*>(ptr), 
                        1
                    );
            }
        };

        BaseControlBlock* control_block;

        template<typename U, typename... Args>
        requires std::constructible_from<U, Args...>
        friend shared_ptr<U> make_shared(Args&&... args);

        template<typename U, typename Alloc, typename... Args>
        shared_ptr<T> allocate_shared(const Alloc& alloc, Args&&... args);

        template<typename U>
        friend class weak_ptr;

        shared_ptr(BaseControlBlock* cp);
        
        shared_ptr(T* ptr, BaseControlBlock* cp)
            : ptr(ptr), control_block(cp)
        {
            ++control_block->shared_count;
        }

        void release()
        {
            if (!control_block)
                return;

            --control_block->shared_count;

            if (!control_block->shared_count)
            {
                control_block->destroy(ptr);

                if (!control_block->weak_count)
                    control_block->dispose(control_block);
            }
        }
    public:
        shared_ptr() : ptr(nullptr), control_block(nullptr) {}

        shared_ptr(T* ptr) : ptr(ptr)
        {
            control_block = 
                new ControlBlockRegular<T, std::default_delete<T>>();
            
            ++control_block->shared_count;
            
            if constexpr (std::is_base_of_v<enable_shared_from_this<T>, T>)
            {
                ptr->sptr = *this;
            }

        }
        
        shared_ptr(const shared_ptr& other) 
            : ptr(other.ptr), control_block(other.control_block) 
        {
            if (control_block)
                ++control_block->shared_count;
        }

        template<typename U>
        requires std::convertible_to<U*, T*>
        shared_ptr(const shared_ptr<U>& other) 
            : ptr(other.ptr), control_block(other.control_block) 
        {
            if (control_block)
                ++control_block->shared_count;
        }
        
        shared_ptr(shared_ptr&& other)
            : ptr(other.ptr), control_block(other.control_block)
            
        {
            other.ptr = nullptr;
            other.control_block = nullptr;
        }

        shared_ptr& operator=(const shared_ptr& other)
        {
            if (this == &other)
                return *this;

            release();

            ptr = other.ptr;
            control_block = other.control_block;
            
            if (other.control_block)
                ++control_block->shared_count;

            return *this;
        }

        template<typename U>
        requires std::convertible_to<U*, T*>
        shared_ptr& operator=(const shared_ptr<U>& other)
        {
            if (control_block != other.control_block)
            {	
                release();

                ptr = static_cast<T*>(other.ptr);
                control_block = other.control_block;
                
                if (control_block)
                    ++control_block->shared_count;
            }

            return *this;
        }

        shared_ptr& operator=(shared_ptr&& other)
        {
            if (this == &other)
                return *this;
        
            release();

            ptr = other.ptr;
            other.ptr = nullptr;
            control_block = other.control_block;
            other.control_block = nullptr;

            return *this;		
        }
        
        template<typename Deleter>
        shared_ptr(T* ptr, Deleter del) : ptr(ptr)
        {
            control_block = new ControlBlockRegular<T, Deleter>(del);
            ++control_block->shared_count;
        }

        ~shared_ptr()
        {
            release();
        }

        size_t use_count() const
        {
            return control_block ? control_block->shared_count : 0;
        }

        void reset()
        {
            release();

            ptr = nullptr;
            control_block = nullptr;
        }

        void swap(shared_ptr& rhs) noexcept
        {
            if (this == &rhs)
                return;

            auto* temp = ptr;
            ptr = rhs.ptr;
            rhs.ptr = temp;

            auto* temp_block = control_block;
            control_block = rhs.control_block;
            rhs.control_block = temp_block;
        }

        T* get() const
        {
            return ptr;
        }

        bool unique() const
        {
            return control_block && control_block->shared_count == 1;
        }

        bool operator!() const
        {
            return ptr == nullptr;
        }

        T& operator*() const
        {
            return *ptr;
        }

        T* operator->() const
        {
            return ptr;
        }
    };

    template<typename T>
    class weak_ptr
    {
    private:
        T* ptr;
        typename shared_ptr<T>::BaseControlBlock* control_block;

        void release()
        {
            if (!control_block)
                return;

            --control_block->weak_count;

            if (!control_block->weak_count && !control_block->shared_count)
                control_block->dispose(control_block);
        }
    public:
        weak_ptr(const shared_ptr<T>& p) 
            : ptr(p.ptr), control_block(p.control_block)
        {
            if (control_block)
                ++control_block->weak_count;
        }

        ~weak_ptr()
        {
            if (!control_block)
                return;

            --control_block->weak_count;

            if (!control_block->weak_count && !control_block->shared_count)
                control_block->dispose(control_block);
        }

        weak_ptr(const weak_ptr<T>& other)
            : ptr(other.ptr), control_block(other.control_block)
        {
            if (control_block)
                ++control_block->weak_count;
        }

        weak_ptr(weak_ptr<T>&& other)
            : ptr(other.ptr), control_block(other.control_block)
        {
            other.ptr = nullptr;
            other.control_block = nullptr;
        }

        weak_ptr& operator=(const weak_ptr<T>& other)
        {
            if (this == &other)
                return *this;

            release();

            ptr = other.ptr;
            control_block = other.control_block;

            if (control_block)
                ++control_block->weak_count;

            return *this;
        }

        weak_ptr& operator=(weak_ptr<T>&& other)
        {
            if (this == &other)
                return *this;

            release();
            
            ptr = other.ptr;
            control_block = other.control_block;

            other.ptr = nullptr;
            other.control_block = nullptr;

            return *this;
        }

        shared_ptr<T> lock()
        {

            if (control_block && control_block->shared_count > 0)
            {
                shared_ptr<T> new_ptr(ptr, control_block);
                return new_ptr;
            }
            
            return {};
        }

        bool operator!() const
        {
            return ptr == nullptr;
        }

        void reset()
        {
            release();

            ptr = nullptr;
            control_block = nullptr;
        }
    };

    template<typename T, typename... Args>
    requires std::constructible_from<T, Args...> 
    shared_ptr<T> make_shared(Args&&... args)
    {
        using ControlBlock = typename shared_ptr<T>::
            template ControlBlockMakeShared<T, std::allocator<T>>;
        
        using Alloc = std::allocator<T>;
        
        using ControlBlockAllocator = typename std::allocator_traits<Alloc>::
            template rebind_alloc<ControlBlock>;

        Alloc alloc_t;
        ControlBlockAllocator alloc;
        ControlBlock* cb = alloc.allocate(1);

        try
        {
            std::allocator_traits<ControlBlockAllocator>::construct(alloc, cb, alloc_t, std::forward<Args>(args)...); 
        } catch(...)
        {
            alloc.deallocate(cb, 1);
            throw;
        }

        shared_ptr<T> result = 
            shared_ptr<T>(&cb->value, 
                    static_cast<BaseControlBlock*>(cb));
        return result;
    }

    template<typename T>
    struct enable_shared_from_this
    {
        weak_ptr<T> sptr;

        shared_ptr<T> shared_from_this() const
        {
            return sptr;
        }

        enable_shared_from_this() {}

        template<typename U>
        friend class shared_ptr;
    };

    struct S : public std::enable_shared_from_this<S>
    {
        std::shared_ptr<S> getObject()
        {
            return shared_from_this();
        }
    };

    struct Base {};

    struct Derived : Base {};

    struct CustomDeleter
    {
        void operator()(int* ptr) const
        {
            std::cout << "Delete object";
            delete ptr;
        }
    };

    struct Test
    {
        Test()
        {
            std::cout << "Test constructor\n";
            throw std::runtime_error("error");
        }
    };

    struct BaseTest
    {
        virtual ~BaseTest() = default;
    };

    struct DerivedTest : public BaseTest
    {
        int value = 42;	
    };
}
