#include <concepts>
#include <cstddef>
#include <cassert>
#include <iostream>
#include <algorithm>
#include <memory>
#include <type_traits>
#include <utility>
#include <variant>

namespace data_structures {
    template<typename... Types>
    class variant;

    template<typename... UTypes>
    struct get_first;

    template<typename... UTypes>
    using FirstType = typename get_first<UTypes...>::type;

    template<typename Func, typename Arg>
    using Result = std::invoke_result_t<Func&&, Arg>;

    template<size_t I, typename Variant>
    struct get_alternative_type {
        using type = decltype(get<I>(std::declval<Variant>()));
    };

    template<size_t I, typename Variant>
    using Alternative = typename get_alternative_type<I, Variant>::type;

    template<typename Func, typename Variant, size_t... Is>
    struct is_visit_valid;

    template<typename Func, typename Variant, size_t... Is>
    struct is_visit_valid {
        static constexpr bool value = 
            (std::is_invocable_v<Func&&, Alternative<Is, Variant>> && ...);
    };

    template<size_t I, typename Func, typename... UTypes, typename Variant>
    requires (std::is_invocable_v<Func&&, Alternative<I, Variant>> && ...)
    Result<Func, const FirstType<UTypes...>&> pick_alternative(Func&& f, Variant&& v) {
        using FirstAlternative = Alternative<0, Variant>;
        std::index_sequence is = std::make_index_sequence<sizeof...(UTypes)>;

        constexpr bool isSameAll = (
            std::is_same_v<Result<Func&&, FirstAlternative>,
            Result<Func, Alternative<is, Variant>>> && ...
        );

        static_assert(isSameAll);

        if constexpr (I < sizeof...(UTypes)) {
            if (I == v.index)
                return std::forward<Func>(f)(get<I>(std::forward<Variant>(v)));
            else
                return pick_alternative<I+1>(std::forward<Func>(f), std::forward<Variant>(v));
        } else 
            throw std::bad_variant_access{};
    }

    template<typename... Types>
    class variant {
    private:
        static constexpr size_t max_size = std::max({sizeof(Types)...});
        static constexpr size_t max_align = std::max({alignof(Types)...});
        static constexpr size_t npos = sizeof...(Types);

        alignas(max_align) char storage[max_size];
        size_t index;
        
        template<size_t I, typename T>
        struct get_type {};

        template<size_t I, typename Head, typename... Tail>
        requires (I > 0)
        struct get_type<I, variant<Head, Tail...>> : get_type<I-1, variant<Tail...>> {};

        template<typename Head, typename... Tail>
        struct get_type<0, variant<Head, Tail...>> {
            using type = Head;
        };

        template<typename T, typename U, size_t Idx = 0>
        struct find_type {
            static constexpr size_t index = 
                std::is_same_v<std::remove_cvref_t<T>, 
                std::remove_cvref_t<U>> ? 
                Idx : 
                npos
            ;
        };

        template<typename T,  typename Head, typename... UTypes, size_t Idx>
        struct find_type<T, variant<Head, UTypes...>, Idx>
            : std::conditional_t<
                std::is_same_v<std::remove_cvref_t<T>, std::remove_cvref_t<Head>>,
                find_type<T, Head, Idx>,
                find_type<T, variant<UTypes...>, Idx + 1>
            > {};

        template<typename T, size_t Idx>
        struct find_type<T, variant<>, Idx> {
            static constexpr size_t index = npos;
        };

        template<typename T, typename U, size_t Idx = 0>
        struct find_convertible_type {
            static constexpr size_t index = 
                std::is_convertible_v<std::remove_cvref_t<T>, 
                std::remove_cvref_t<U>> ? 
                Idx : 
                npos
            ;
        };

        template<typename T,  typename Head, typename... UTypes, size_t Idx>
        struct find_convertible_type<T, variant<Head, UTypes...>, Idx>
            : std::conditional_t<
                std::is_convertible_v<std::remove_cvref_t<T>, std::remove_cvref_t<Head>>,
                find_convertible_type<T, Head, Idx>,
                find_convertible_type<T, variant<UTypes...>, Idx + 1>
            > {};

        template<typename T, size_t Idx>
        struct find_convertible_type<T, variant<>, Idx> {
            static constexpr size_t index = npos;
        };
        
        template<typename T, typename... UTypes>
        struct count_convertible {
            static constexpr size_t value = 
                (static_cast<size_t>(
                    std::is_convertible_v<std::remove_cvref_t<T>, 
                    std::remove_cvref_t<UTypes>>) + ... + 0
                );
        };

        template<typename T, typename... UTypes>
        struct find_convertible {
            static constexpr size_t count = count_convertible<T, UTypes...>::value;
            static constexpr bool has_one_match = count == 1;
            static constexpr size_t index = 
                has_one_match ? 
                find_convertible_type<T, variant<UTypes...>>::index : 
                npos
            ;
        };

        template<typename T, typename... UTypes>
        struct select_type {
            static constexpr size_t exact_index = 
                find_type<T, variant<UTypes...>>::index;
            static constexpr size_t convertible_index = 
                find_convertible<T, UTypes...>::index;
            static constexpr size_t index = 
                exact_index != npos ? 
                exact_index : 
                convertible_index;
        };

        template<typename T, typename... UTypes>
        struct count_type {
            static constexpr size_t value = 
                (static_cast<size_t>(std::is_same_v<T, UTypes>) + ... + 0);
        };

        
        template<size_t I, typename... UTypes>
        requires (I < sizeof...(UTypes))
        friend decltype(auto) get(variant<UTypes...>& v);

        template<size_t I, typename... UTypes>
        requires (I < sizeof...(UTypes))
        friend decltype(auto) get(const variant<UTypes...>& v);

        template<size_t I, typename... UTypes>
        requires (I < sizeof...(UTypes))
        friend decltype(auto) get(variant<UTypes...>&& v);

        template<size_t I, typename... UTypes>
        requires (I < sizeof...(UTypes))
        friend decltype(auto) get(const variant<UTypes...>&& v);
        
        template<typename T, typename... UTypes>
        friend bool holds_alternative(const variant<UTypes...>& v);
        
        template<size_t I, typename... UTypes>
        requires (I < sizeof...(UTypes))
        friend decltype(auto) get_if(const variant<UTypes...>* v);
        
        template<size_t I, typename... UTypes>
        requires (I < sizeof...(UTypes))
        friend decltype(auto) get_if(variant<UTypes...>* v);

        template<typename T, typename... UTypes>
        requires (variant<UTypes...>::template count_type<T, UTypes...>::value == 1)
        friend T* get_if(variant<UTypes...>* v);

        template<typename T, typename... UTypes>
        requires (variant<UTypes...>::template count_type<T, UTypes...>::value == 1)
        friend const T* get_if(const variant<UTypes...>* v);

        template<size_t I, typename Func, typename... UTypes>
        requires (std::is_invocable_v<Func&&, const UTypes&> && ...)
        friend Result<Func, const FirstType<UTypes...>&> pick_alternative(Func&& f, const variant<UTypes...>& v);

        template<size_t I, typename Func, typename... UTypes>
        requires (std::is_invocable_v<Func&&, UTypes&> && ...)
        friend Result<Func, FirstType<UTypes...>&> pick_alternative(Func&& f, variant<UTypes...>& v);

        template<size_t I = 0>
        void destroy() {
            if constexpr (I < npos) {
                if (index == I) {
                    using T = typename get_type<I, variant<Types...>>::type;
                    reinterpret_cast<T*>(storage)->~T();
                    index = npos;
                } else {
                    destroy<I + 1>();
                }
            }
        }

        template<size_t I = 0>
        void copy_from(const variant& other) {
            if constexpr (I < npos) {
                if (other.index == I) {
                    using T = typename get_type<I, variant>::type;
                    const T* ptr = reinterpret_cast<const T*>(other.storage);
                    new (storage) T(*ptr);
                    index = I;
                } else {
                    copy_from<I+1>(other);
                }
            }
        }

        template<size_t I = 0>
        void move_from(variant&& other) {
            if constexpr (I < npos) {
                if (other.index == I) {
                    using T = typename get_type<I, variant<Types...>>::type;
                    T* ptr = reinterpret_cast<T*>(other.storage);
                    new (storage) T(std::move(*ptr));
                    index = I;
                } else {
                    move_from<I+1>(std::move(other));
                }
            }
        }

        
    public:
        template<typename U>
        using selection = select_type<U, Types...>;

        template<typename U>
        requires (select_type<U, Types...>::index != npos)
        variant(U&& value) : index(selection<U>::index) {
            using type = typename get_type<selection<U>::index, variant<Types...>>::type;
            new (storage) type(std::forward<U>(value));
        }

        variant() : index(npos) {};

        variant(const variant& other) : index(npos) {
            copy_from(other);
        }
        
        variant(variant&& other) : index(npos) {
            move_from(std::move(other));
        }

        ~variant() {
            destroy();
        }

        variant& operator=(const variant& other) {
            if (this == &other)
                return *this;

            destroy();

            copy_from(other);

            return *this;
        }

        variant& operator=(variant&& other) {
            if (this == &other)
                return *this;

            destroy();

            move_from(std::move(other));

            return *this;
        }

            
        void test() {
            variant<int, std::string> v(42);

            assert(*get_if<int>(&v) == 42);
            assert(get_if<std::string>(&v) == nullptr);
            // assert(get_if<double>(&v) == nullptr); // Теперь не скомпилируется
        }
    };

    struct Test {
        Test() {
            std::cout << "Construscted\n";
        }

        Test(Test&& other) {
            std::cout << "Move constructor\n";
        }

        ~Test() {
            std::cout << "Destroyed\n";
        }
    };

    template<typename... UTypes>
    struct get_first;

    template<typename Head, typename... Tail>
    struct get_first<Head, Tail...> {
        using type = Head;
    };

    template<size_t I, typename... UTypes>
    requires (I < sizeof...(UTypes))
    decltype(auto) get(variant<UTypes...>& v) {
        if (I != v.index)
            throw std::bad_variant_access{};

        using type = 
            typename variant<UTypes...>::template get_type<I, variant<UTypes...>>::type;
        return *reinterpret_cast<type*>(v.storage);
    }

    template<size_t I, typename... UTypes>
    requires (I < sizeof...(UTypes))
    decltype(auto) get(const variant<UTypes...>& v) {
        if (I != v.index)
            throw std::bad_variant_access{};

        using type = 
            typename variant<UTypes...>::template get_type<I, variant<UTypes...>>::type;
        return *reinterpret_cast<const type*>(v.storage);
    }

    template<size_t I, typename... UTypes>
    requires (I < sizeof...(UTypes))
    decltype(auto) get(variant<UTypes...>&& v) {
        if (I != v.index)
            throw std::bad_variant_access{};

        using type =
            typename variant<UTypes...>::template get_type<I, variant<UTypes...>>::type;
        return std::move(*reinterpret_cast<type*>(v.storage));
    }

    template<size_t I, typename... UTypes>
    requires (I < sizeof...(UTypes))
    decltype(auto) get(const variant<UTypes...>&& v) {
        if (I != v.index)
            throw std::bad_variant_access{};

        using type = 
            typename variant<UTypes...>::template get_type<I, variant<UTypes...>>::type;
        return std::move(*reinterpret_cast<const type*>(v.storage));
    }

    template<typename T, typename... UTypes>
    bool holds_alternative(const variant<UTypes...>& v) {
        size_t idx = variant<UTypes...>::template find_type<T, variant<UTypes...>>::index;
        return idx == v.index;
    }

    template<size_t I, typename... UTypes>
    requires (I < sizeof...(UTypes))
    decltype(auto) get_if(const variant<UTypes...>* v) {
        if (v == nullptr)
            return nullptr;

        if (I != v->index)
            return nullptr;

        using T = 
            typename variant<UTypes...>::template get_type<I, variant<UTypes...>>::type;
        return reinterpret_cast<const T*>(v->storage);
    }

    template<size_t I, typename... UTypes>
    requires (I < sizeof...(UTypes))
    decltype(auto) get_if(variant<UTypes...>* v) {
        if (v == nullptr)
            return nullptr;

        if (I != v->index)
            return nullptr;

        using T = 
            typename variant<UTypes...>::template get_type<I, variant<UTypes...>>::type;
        return reinterpret_cast<T*>(v->storage);
    }

    template<typename T, typename... UTypes>
    requires (variant<UTypes...>::template count_type<T, UTypes...>::value == 1)
    T* get_if(variant<UTypes...>* v) {
        if (v == nullptr)
            return nullptr;

        constexpr size_t idx = 
            variant<UTypes...>::template find_type<T, variant<UTypes...>>::index;

        if constexpr (idx == variant<UTypes...>::npos)
            return nullptr;
        else {
            if (idx != v->index)
            return nullptr;

            using type = 
                typename variant<UTypes...>::template get_type<idx, variant<UTypes...>>::type;

            return reinterpret_cast<type*>(v->storage);
        }
    }

    template<typename T, typename... UTypes>
    requires (variant<UTypes...>::template count_type<T, UTypes...>::value == 1)
    const T* get_if(const variant<UTypes...>* v) {
        if (v == nullptr)
            return nullptr;

        constexpr size_t idx = 
            variant<UTypes...>::template find_type<T, variant<UTypes...>>::index;

        if constexpr (idx == variant<UTypes...>::npos)
            return nullptr;
        else {
            if (idx != v->index)
            return nullptr;

            using type = 
                typename variant<UTypes...>::template get_type<idx, variant<UTypes...>>::type;

            return reinterpret_cast<const type*>(v->storage);
        }
    }

    template<typename Func, typename... UTypes>
    decltype(auto) visit(Func&& f, variant<UTypes...>& v) {
        return pick_alternative<0>(std::forward<Func>(f), v);
    }

    template<typename Func, typename... UTypes>
    decltype(auto) visit(Func&& f, const variant<UTypes...>& v) {
        return pick_alternative<0>(std::forward<Func>(f), v);
    }

    template<typename Func, typename... UTypes>
    decltype(auto) visit(Func&& f, variant<UTypes...>&& v) {
        return pick_alternative<0>(std::forward<Func>(f), std::move(v));
    }

    template<typename Func, typename... UTypes>
    decltype(auto) visit(Func&& f, const variant<UTypes...>&& v) {
        return pick_alternative<0>(std::forward<Func>(f), std::move(v));
    }
}
