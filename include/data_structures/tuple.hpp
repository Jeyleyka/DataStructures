#include <tuple>
#include <type_traits>
#include <cassert>
#include <utility>
#include <functional>

namespace data_structures {
    template<typename... Args>
    class tuple;

    template<>
    class tuple<> {

    };

    template<typename This, typename Other, std::size_t... Is>
    concept Assignable = 
        (std::is_assignable_v<
            decltype(get<Is>(std::declval<This>())), 
            decltype(get<Is>(std::declval<Other>()))
        > && ...);

    template<typename This, typename Other, typename Seq>
    struct is_assignable_tuple;

    template<typename This, typename Other, std::size_t... Is>
    struct is_assignable_tuple<This, Other, std::index_sequence<Is...>>
        : std::bool_constant<Assignable<This, Other, Is...>> {};

    template<typename This, typename Other, typename Seq>
    concept AssignableTuple = is_assignable_tuple<This, Other, Seq>::value;

    template<std::size_t I, typename... Types>
    requires (I < sizeof...(Types))
    decltype(auto) get(tuple<Types...>& t);

    template<typename Head, typename...Tail>
    class tuple<Head, Tail...> {
    private:
        Head head;
        tuple<Tail...> tail;

        template<std::size_t I, typename... Types>
        requires (I < sizeof...(Types))
        friend decltype(auto) get(tuple<Types...>& t);

        template<std::size_t I, typename... Types>
        requires (I < sizeof...(Types))
        friend decltype(auto) get(const tuple<Types...>& t);

        template<std::size_t I, typename HHead, typename... TTail>
        requires (I < sizeof...(TTail) + 1)
        friend decltype(auto) get(tuple<HHead, TTail...>&& t);
        
        template<std::size_t I, typename HHead, typename... TTail>
        requires (I < sizeof...(TTail) + 1)
        friend decltype(auto) get(const tuple<HHead, TTail...>&& t);

        public:
        template<typename THead, typename... TTail>
        requires (std::is_constructible_v<Head, THead&&> && sizeof...(Tail) == sizeof...(TTail) && (std::is_constructible_v<Tail, TTail&&> && ...))
        tuple(THead&& head, TTail&&... tail)
            : head(std::forward<THead>(head)), tail(std::forward<TTail>(tail)...) {}

        template<std::size_t... Is, typename Other>
        void assign_elements(Other&& other, std::index_sequence<Is...>) {
            ((get<Is>(*this) = get<Is>(std::forward<Other>(other))), ...);
        }

        template<typename... Types>
        requires (sizeof...(Types) == 1 + sizeof...(Tail)) && 
        (AssignableTuple<tuple<Head, Tail...>&, 
            const tuple<Types...>&, 
            std::make_index_sequence<sizeof...(Types)>>)
        tuple& operator=(const tuple<Types...>& other) {
            assign_elements(other, std::make_index_sequence<1 + sizeof...(Tail)>{});
            return *this;
        }

        template<typename... Types>
        requires (sizeof...(Types) == 1 + sizeof...(Tail)) &&
        (AssignableTuple<tuple<Head, Tail...>&, tuple<Types...>&&, std::make_index_sequence<sizeof...(Types)>>)
        tuple& operator=(tuple<Types...>&& other) {
            assign_elements(std::move(other), std::make_index_sequence<1 + sizeof...(Tail)>{});
            return *this;
        }
    };

    template<typename... Types>
    tuple(Types...) -> tuple<Types...>;

    template<std::size_t I, typename... Types>
    requires (I < sizeof...(Types))
    decltype(auto) get(tuple<Types...>& t) {
        if constexpr (I == 0)
            return (t.head);
        else
            return get<I-1>(t.tail);
    }

    template<std::size_t I, typename... Types>
    requires (I < sizeof...(Types))
    decltype(auto) get(const tuple<Types...>& t) {
        if constexpr (I == 0)
            return (t.head);
        else
            return get<I-1>(t.tail);
    }

    template<std::size_t I, typename Head, typename... Tail>
    requires (I < sizeof...(Tail) + 1)
    decltype(auto) get(tuple<Head, Tail...>&& t) {
        if constexpr (I == 0)
            return std::forward<Head>(t.head);
        else
            return get<I-1>(std::move(t.tail));
    }

    template<std::size_t I, typename Head, typename... Tail>
    requires (I < sizeof...(Tail) + 1)
    decltype(auto) get(const tuple<Head, Tail...>&& t) {
        if constexpr (I == 0)
            return std::forward<const Head>(t.head);
        else
            return get<I-1>(std::move(t.tail));
    }
}

namespace std {
    template<typename... Types>
    struct tuple_size<data_structures::tuple<Types...>> 
        : std::integral_constant<std::size_t, sizeof...(Types)> {};

    template<std::size_t I, typename T>
    struct tuple_element {};

    template<std::size_t I, typename Head, typename... Tail> 
    requires (I > 0)
    struct tuple_element<I, data_structures::tuple<Head, Tail...>> 
        : tuple_element<I-1, data_structures::tuple<Tail...>> {};

    template<std::size_t I, typename Head, typename... Tail> 
    requires (I > 0)
    struct tuple_element<I, const data_structures::tuple<Head, Tail...>> 
        : tuple_element<I-1, const data_structures::tuple<Tail...>> {};

    template<typename Head, typename... Tail>
    struct tuple_element<0, data_structures::tuple<Head, Tail...>> {
        using type = Head;
    };

    template<typename Head, typename... Tail>
    struct tuple_element<0, const data_structures::tuple<Head, Tail...>> {
        using type = const Head;
    };
}

namespace data_structures {
    template<std::size_t I, typename T>
    using tuple_element_t = typename std::tuple_element<I, T>::type;

    template<typename T>
    constexpr std::size_t tuple_size_v = std::tuple_size<T>::value;

    template<typename T>
    struct is_tuple : std::false_type {};

    template<typename... Types>
    struct is_tuple<tuple<Types...>> : std::true_type {};

    struct ignore_t {
        template<typename T>
        const ignore_t& operator=(T&&) const noexcept {
            return *this;
        }
    };

    inline constexpr ignore_t ignore{};

    template<typename T>
    struct convert {
        using type = std::conditional_t<
            std::is_same_v<std::remove_cvref_t<T>, ignore_t>,
            ignore_t, 
            T&
        >;
    };

    template<typename T>
    using convert_t = typename convert<T>::type;

    template<typename T>
    concept TupleType = is_tuple<std::remove_cvref_t<T>>::value;

    template<typename... Tuples>
    struct concat;

    template<typename... T>
    struct concat<tuple<T...>> {
        using type = tuple<T...>;
    };

    template<>
    struct concat<> {
        using type = tuple<>;
    };

    template<typename... T, typename... U, typename... Others>
    struct concat<tuple<T...>, tuple<U...>, Others...> {
        using type = typename concat<tuple<T..., U...>, Others...>::type;
    };

    template<std::size_t... Is, typename Tuple>
    requires (sizeof...(Is) == tuple_size_v<std::remove_cvref_t<Tuple>>)
    std::remove_cvref_t<Tuple> copy_tuple(std::index_sequence<Is...>, Tuple&& t) {
        return {get<Is>(std::forward<Tuple>(t))...};
    }

    template<std::size_t... Is, std::size_t... Is2, typename T, typename U>
    requires (sizeof...(Is) == tuple_size_v<std::remove_cvref_t<T>>) 
    && (sizeof...(Is2) == tuple_size_v<std::remove_cvref_t<U>>)
    typename concat<std::remove_cvref_t<T>, std::remove_cvref_t<U>>::type
        tuple_cat_impl(std::index_sequence<Is...>, 
                   std::index_sequence<Is2...>, 
                   T&& t, 
                   U&& u) {
        return {get<Is>(std::forward<T>(t))..., get<Is2>(std::forward<U>(u))...};
    }

    tuple<> tuple_cat() {
        return {};
    }

    template<typename T>
    requires TupleType<T>
    std::remove_cvref_t<T> tuple_cat(T&& t) {
        return copy_tuple(
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<T>>>{}, 
            std::forward<T>(t)
        );
    }

    template<typename T, typename U, typename... Others>
    requires (TupleType<T> && TupleType<U>) && (TupleType<Others> && ...)
    typename concat<std::remove_cvref_t<T>, 
        std::remove_cvref_t<U>, 
        std::remove_cvref_t<Others>...>::type 
        tuple_cat(T&& t, U&& u, Others&&... others) {
        auto res1 = tuple_cat_impl(
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<T>>>{},
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<U>>>{},
            std::forward<T>(t),
            std::forward<U>(u)
        );

        return tuple_cat(
            std::move(res1), 
            std::forward<Others>(others)...
        );
    }

    template<typename... Types>
    tuple<std::remove_cvref_t<Types>...> make_tuple(Types&&... elems) {
        return tuple<std::remove_cvref_t<Types>...>(std::forward<Types>(elems)...);
    }

    template<typename... Types>
    tuple<convert_t<Types>...> tie(Types&... elems) {
        return tuple<convert_t<Types>...>(elems...);
    }

    template<typename Func, typename T, std::size_t... Is>
    decltype(auto) apply_impl(Func&& f, T&& t, std::index_sequence<Is...>) {
        return std::invoke(std::forward<Func>(f), get<Is>(std::forward<T>(t))...);
    }

    template<typename Func, typename T>
    decltype(auto) apply(Func&& f, T&& t) {
        return apply_impl(std::forward<Func>(f), std::forward<T>(t), std::make_index_sequence<tuple_size_v<std::remove_cvref_t<T>>>{});
    }

    template<typename T, typename Tuple>
    T make_from_tuple(Tuple&& t) {
        return data_structures::apply([](auto&&... args) -> T {
            return T(std::forward<decltype(args)>(args)...);
        }, std::forward<Tuple>(t));
    }

    template<typename Func, typename T, std::size_t... Is>
    void for_each_impl(Func&& f, T&& t, std::index_sequence<Is...>) {
        (std::invoke(f, get<Is>(std::forward<T>(t))), ...);
    }

    template<typename Func, typename Tuple>
    void for_each(Tuple&& t, Func&& f) {
        for_each_impl(
            std::forward<Func>(f), 
            std::forward<Tuple>(t), 
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<Tuple>>>{}
        );
    }
}
