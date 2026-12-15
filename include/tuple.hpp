#include <iostream>
#include <memory>
#include <tuple>
#include <type_traits>
#include <string>
#include <cassert>
#include <utility>

template<typename... Args>
class tuple;

template<>
class tuple<> {

};

template<size_t I, typename... Types>
decltype(auto) get(tuple<Types...>& t);

template<typename Head, typename...Tail>
class tuple<Head, Tail...> {
private:
    Head head;
    tuple<Tail...> tail;

    template<size_t I, typename... Types>
    requires (I < sizeof...(Types))
    friend decltype(auto) get(tuple<Types...>& t);

    template<size_t I, typename... Types>
    requires (I < sizeof...(Types))
    friend decltype(auto) get(const tuple<Types...>& t);

    template<size_t I, typename... Types>
    requires (I < sizeof...(Types))
    friend decltype(auto) get(tuple<Types...>&& t);
    
    template<size_t I, typename... Types>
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

template<typename... Types>
struct tuple_size;

namespace std  {

    template<typename... Types>
    struct tuple_size<::tuple<Types...>> : std::integral_constant<size_t, sizeof...(Types)> {};
}

template<typename T>
constexpr size_t tuple_size_v = std::tuple_size<T>::value;


namespace std {
    template<size_t I, typename T>
    struct tuple_element {};

    template<size_t I, typename Head, typename... Tail> 
    requires (I > 0)
    struct tuple_element<I, ::tuple<Head, Tail...>> : tuple_element<I-1, ::tuple<Tail...>> {};

    template<size_t I, typename Head, typename... Tail> 
    requires (I > 0)
    struct tuple_element<I, const ::tuple<Head, Tail...>> : tuple_element<I-1, const ::tuple<Tail...>> {};

    template<typename Head, typename... Tail>
    struct tuple_element<0, ::tuple<Head, Tail...>> {
        using type = Head;
    };

    template<typename Head, typename... Tail>
    struct tuple_element<0, const ::tuple<Head, Tail...>> {
        using type = const Head;
    };
}

template<size_t I, typename T>
using tuple_element_t = typename std::tuple_element<I, T>::type;

template<typename T>
void calc(T&& value) {}

template<size_t I, typename... Types>
requires (I < sizeof...(Types))
decltype(auto) get(tuple<Types...>& t) {
    if constexpr (I == 0)
        return (t.head);
    else
        return get<I-1>(t.tail);
}

template<size_t I, typename... Types>
requires (I < sizeof...(Types))
decltype(auto) get(const tuple<Types...>& t) {
    if constexpr (I == 0)
        return (t.head);
    else
        return get<I-1>(t.tail);
}

template<size_t I, typename... Types>
requires (I < sizeof...(Types))
decltype(auto) get(tuple<Types...>&& t) {
    if constexpr (I == 0)
        return std::move(t.head);
    else
        return get<I-1>(std::move(t.tail));
}

template<size_t I, typename... Types>
requires (I < sizeof...(Types))
decltype(auto) get(const tuple<Types...>&& t) {
    if constexpr (I == 0)
        return std::move(t.head);
    else
        return get<I-1>(std::move(t.tail));
}

template<typename... Types>
struct type_count {
    static constexpr size_t value = sizeof...(Types);
};

template<typename T, typename... Types> 
struct type_contains {
    static constexpr bool value = (std::is_same_v<T, Types> || ...);
};

template<typename T, typename... Types>
struct type_count_matches {
    static constexpr size_t value = (std::is_same_v<T, Types> + ...);
};

template<typename T, typename... Types>
struct all_same_ass {
    static constexpr size_t value = (std::is_same_v<T, Types> && ...);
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
struct concat<tuple<>> {
    using type = tuple<>;
};

template<>
struct concat<> {
    using type = tuple<>;
};

template<typename... T, typename... U, typename... Others>
struct concat<tuple<T...>, tuple<U...>, Others...> {
    using type = typename concat<tuple<T..., U...>, Others...>::type;
};

template<typename T, typename U>
typename concat<T, U>::type make_tuple_from(T a, U b) {
    return typename concat<T, U>::type(get<0>(a), get<1>(a), get<0>(b), get<1>(b));
}

template<size_t... Is, typename Tuple>
requires (sizeof...(Is) == tuple_size_v<std::remove_cvref_t<Tuple>>)
std::remove_cvref_t<Tuple> copy_tuple(std::index_sequence<Is...> s, Tuple&& t) {
    return {get<Is>(std::forward<Tuple>(t))...};
}

template<size_t... Is, size_t... Is2, typename T, typename U>
requires (sizeof...(Is) == tuple_size_v<std::remove_cvref_t<T>>) && (sizeof...(Is2) == tuple_size_v<std::remove_cvref_t<U>>)
typename concat<std::remove_cvref_t<T>, std::remove_cvref_t<U>>::type copy_tuple(std::index_sequence<Is...> s, std::index_sequence<Is2...> s2, T&& t, U&& u) {
    return {get<Is>(std::forward<T>(t))..., get<Is2>(std::forward<U>(u))...};
}

template<typename... Tuples>
concat<std::remove_cvref_t<Tuples>...>::type tuple_cat(Tuples&&... tuples) {

}

template<typename T>
std::remove_cvref_t<T> tuple_cat(T&& t) {
    return copy_tuple(std::make_index_sequence<tuple_size_v<std::remove_cvref_t<T>>>{}, std::forward<T>(t));
}

template<typename T, typename U, typename... Others>
typename concat<std::remove_cvref_t<T>, std::remove_cvref_t<U>, std::remove_cvref_t<Others>...>::type tuple_cat(T&& t, U&& u, Others&&... others) {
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

int main()
{
    tuple<int, char, double> a{10, 'A', 3.14};

    static_assert(std::tuple_size_v<decltype(a)> == 3);

    static_assert(std::is_same_v<
        std::tuple_element_t<0, decltype(a)>, int
    >);

    static_assert(std::is_same_v<
        std::tuple_element_t<1, decltype(a)>, char
    >);

    auto [x, y, z] = a;        // копирование элементов
    auto& [x1, y1, z1] = a;   // ссылки на элементы
    const auto& [x2, y2, z2] = a; // константные ссылки
}
