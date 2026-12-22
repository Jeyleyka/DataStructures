#include <iostream>
#include <memory>
#include <tuple>
#include <type_traits>
#include <string>
#include <cassert>
#include <utility>

namespace data_structures {
    template<typename... Args>
    class tuple;

    template<>
    class tuple<> {

    };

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

        template<std::size_t I, typename... Types>
        requires (I < sizeof...(Types))
        friend decltype(auto) get(tuple<Types...>&& t);
        
        template<std::size_t I, typename... Types>
        requires (I < sizeof...(Types))
        friend decltype(auto) get(const tuple<Types...>&& t);

        public:
        template<typename THead, typename... TTail>
        requires (std::is_constructible_v<Head, THead&&> && sizeof...(Tail) == sizeof...(TTail) && (std::is_constructible_v<Tail, TTail&&> && ...))
        tuple(THead&& head, TTail&&... tail)
            : head(std::forward<THead>(head)), tail(std::forward<TTail>(tail)...) {}

        template<typename... Ts, typename... Us>
        tuple tuple_cat(tuple<Ts...>& t1, tuple<Us...>& t2) {
            return tuple(t1);
        }
    };

    template<typename T, typename U>
    struct tuple_cat_type {};

    template<typename... Ts, typename... Us>
    struct tuple_cat_type<tuple<Ts...>, tuple<Us...>> {
        using type = tuple<Ts..., Us...>;
    };

    template<typename T>
    void calc(T&& value) {}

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

    template<std::size_t I, typename... Types>
    requires (I < sizeof...(Types))
    decltype(auto) get(tuple<Types...>&& t) {
        if constexpr (I == 0)
            return std::move(t.head);
        else
            return get<I-1>(std::move(t.tail));
    }

    template<std::size_t I, typename... Types>
    requires (I < sizeof...(Types))
    decltype(auto) get(const tuple<Types...>&& t) {
        if constexpr (I == 0)
            return std::move(t.head);
        else
            return get<I-1>(std::move(t.tail));
    }
}

namespace std  {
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

    template<typename... Types>
    struct type_count {
        static constexpr std::size_t value = sizeof...(Types);
    };

    template<typename T, typename... Types> 
    struct type_contains {
        static constexpr bool value = (std::is_same_v<T, Types> || ...);
    };

    template<typename T, typename... Types>
    struct type_count_matches {
        static constexpr std::size_t value = (std::size_t{0} + ... + std::is_same_v<T, Types>);
    };

    template<typename T, typename... Types>
    struct all_same_as {
        static constexpr bool value = (std::is_same_v<T, Types> && ...);
    };

    template<typename... Types>
    struct last_type {};

    template<typename Head, typename... Tail>
    struct last_type<Head, Tail...> : last_type<Tail...>{};

    template<typename T>
    struct last_type<T> {
        using type = T;
    };

    template<typename... Types>
    struct first_type {};

    template<typename Head, typename... Tail>
    struct first_type<Head, Tail...> {
        using type = Head;
    };

    template<typename... Types>
    struct pop_front {};

    template<typename Head, typename... Tail>
    struct pop_front<Head, Tail...> {
        using type = tuple<Tail...>;
    };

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

    template<typename T, size_t... Is>
    typename concat<T>::type make_one_tuple(T&& t, std::index_sequence<Is...>) {
        return {get<Is>(std::forward<T>(t))...};
    }

    template<typename T, typename U, std::size_t... Is, std::size_t... Is2>
    typename concat<std::remove_cvref_t<T>, std::remove_cvref_t<U>>::type 
    make_one_from_two(T&& t, U&& u, std::index_sequence<Is...>, std::index_sequence<Is2...>) {
        return {
            get<Is>(std::forward<T>(t))...,
            get<Is2>(std::forward<U>(u))...
        };
    }

    template<typename T, typename U>
    typename concat<std::remove_cvref_t<T>, std::remove_cvref_t<U>>::type 
    make_tuple_from(T&& t, U&& u) {
        return make_one_from_two(
            std::forward<T>(t), 
            std::forward<U>(u), 
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<T>>>{}, 
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<U>>>{}
        );
    }

    template<typename T, typename U, typename... Tuples>
    typename concat<
        std::remove_cvref_t<T>, 
        std::remove_cvref_t<U>, 
        std::remove_cvref_t<Tuples>...
    >::type 
    make_tuple_from(T&& t, U&& u, Tuples&&... tuples) {
        auto res1 = make_one_from_two(
            std::forward<T>(t), 
            std::forward<U>(u), 
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<T>>>{}, 
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<U>>>{}
        );

        return make_tuple_from(
            std::move(res1), 
            std::forward<Tuples>(tuples)...
        );
    }

    template<std::size_t... Is, typename Tuple>
    requires (sizeof...(Is) == tuple_size_v<std::remove_cvref_t<Tuple>>)
    std::remove_cvref_t<Tuple> copy_tuple(std::index_sequence<Is...>, Tuple&& t) {
        return {get<Is>(std::forward<Tuple>(t))...};
    }

    template<std::size_t... Is, size_t... Is2, typename T, typename U>
    requires (sizeof...(Is) == tuple_size_v<std::remove_cvref_t<T>>) 
    && (sizeof...(Is2) == tuple_size_v<std::remove_cvref_t<U>>)
    typename concat<std::remove_cvref_t<T>, std::remove_cvref_t<U>>::type
        copy_tuple(std::index_sequence<Is...>, 
                   std::index_sequence<Is2...>, 
                   T&& t, 
                   U&& u) {
        return {get<Is>(std::forward<T>(t))..., get<Is2>(std::forward<U>(u))...};
    }

    template<typename... Tuples>
    concat<std::remove_cvref_t<Tuples>...>::type tuple_cat(Tuples&&... tuples) {

    }

    template<typename T>
    std::remove_cvref_t<T> tuple_cat(T&& t) {
        return copy_tuple(
            std::make_index_sequence<tuple_size_v<std::remove_cvref_t<T>>>{}, 
            std::forward<T>(t)
        );
    }

    template<typename T, typename U, typename... Others>
    typename concat<std::remove_cvref_t<T>, 
        std::remove_cvref_t<U>, 
        std::remove_cvref_t<Others>...>::type 
        tuple_cat(T&& t, U&& u, Others&&... others) {
        auto res1 = copy_tuple(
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
    tuple<Types&...> tie(Types&... elems) {
        return tuple<Types&...>(elems...);
    }
}
