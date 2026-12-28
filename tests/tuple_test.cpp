#include <compare>
#include <gtest/gtest.h>
#include <type_traits>
#include <utility>
#include <memory>
#include <data_structures/tuple.hpp>

using data_structures::get;
using data_structures::tuple;
using data_structures::concat;
using data_structures::tuple_cat;
using data_structures::make_tuple;
using data_structures::tie;
using data_structures::ignore;
using data_structures::apply;
using data_structures::make_from_tuple;
using data_structures::for_each;

template<typename... Args>
concept TupleCatCallable = requires(Args&&... args) {
    tuple_cat(std::forward<Args>(args)...);
};

template<std::size_t I, typename T>
concept GetCallable = requires(T&& t) {
    get<I>(std::forward<T>(t));
};

template<typename T, typename U>
concept AssignableTuples = requires(T& lhs, U&& rhs) {
    lhs = std::forward<U>(rhs);
};

struct Point {
    int x;
    double y;

    Point(int x, double y) : x(x), y(y) {}
    Point(){}
    Point(std::unique_ptr<int> ptr) : x(*ptr) {}
};

struct Wrapper {
    int& value;

    explicit Wrapper(int& value) : value(value) {}
};

struct A {};
struct B {};

template<typename T1, typename T2>
concept EqComparable = requires (
    const T1& lhs,
    const T2& rhs
) {
    lhs == rhs;
};

template<typename T1, typename T2>
concept ThreeWayComparable = requires(const T1& lhs, const T2& rhs) {
    lhs <=> rhs;
};

static_assert(!ThreeWayComparable<tuple<int>, tuple<int, double>>);
static_assert(ThreeWayComparable<tuple<int>, tuple<double>>);

TEST(TupleTest, DefaultConstructsEmptyTuple) {
    tuple<> value;

    SUCCEED();
}

TEST(TupleTest, ConstructsWithValues) {
    tuple<int, double, char> value{42, 3.14, 'a'};

    EXPECT_EQ(get<0>(value), 42);
    EXPECT_DOUBLE_EQ(get<1>(value), 3.14);
    EXPECT_EQ(get<2>(value), 'a');
}

TEST(TupleTest, ConstructsWithConstValues) {
    tuple<const int, const char, const double> value{42, 'a', 3.14};

    static_assert(std::is_same_v<
        decltype(get<0>(value)),
        const int&
    >);

    EXPECT_EQ(get<0>(value), 42);

    static_assert(std::is_same_v<
        decltype(get<1>(value)),
        const char&
    >);

    EXPECT_EQ(get<1>(value), 'a');

    static_assert(std::is_same_v<
        decltype(get<2>(value)),
        const double&
    >);

    EXPECT_DOUBLE_EQ(get<2>(value), 3.14);
}

TEST(TupleTest, ValuesCanBeMovedFromRvalueTuple) {
    tuple<int, char, double> t{42, 'a', 3.14};

    static_assert(std::is_same_v<
        decltype(get<0>(std::move(t))),
        int&&
    >);
    
    auto x = get<0>(std::move(t));

    EXPECT_EQ(x, 42);
}

TEST(TupleTest, ValuesCanBeCopied) {
    tuple<int, char, double> t{42, 'a', 3.14};

    static_assert(std::is_same_v<
        decltype(get<0>(t)),
        int&
    >);
    
    auto x = get<0>(t);
    x = 100;

    EXPECT_EQ(get<0>(t), 42);
}

TEST(TupleTest, SupportsSingleElement) {
    tuple<int> value{42};

    EXPECT_EQ(get<0>(value), 42);
}

TEST(TupleTest, GetWithLvalueTuple) {
    tuple<int, char, double> t{42, 'a', 3.14};

    EXPECT_EQ(get<0>(t), 42);

    static_assert(std::is_same_v<
        decltype(get<0>(t)),
        int&
    >);

    EXPECT_EQ(get<1>(t), 'a');
    static_assert(std::is_same_v<
        decltype(get<1>(t)),
        char&
    >);

    EXPECT_EQ(get<2>(t), 3.14);
    static_assert(std::is_same_v< decltype(get<2>(t)),
        double&
    >);
}


TEST(TupleTest, GetWithConstLvalueTuple) {
    const tuple<int, char, double> t{42, 'a', 3.14};

    EXPECT_EQ(get<0>(t), 42);

    static_assert(std::is_same_v<
        decltype(get<0>(t)),
        const int&
    >);

    EXPECT_EQ(get<1>(t), 'a');
    static_assert(std::is_same_v<
        decltype(get<1>(t)),
        const char&
    >);

    EXPECT_EQ(get<2>(t), 3.14);
    static_assert(std::is_same_v< decltype(get<2>(t)),
        const double&
    >);
}

TEST(TupleTest, GetWithRvalueTuple) {
    tuple<int, char, double> t{42, 'a', 3.14};

    static_assert(std::is_same_v<
        decltype(get<0>(std::move(t))),
        int&&
    >);
    
    static_assert(std::is_same_v<
        decltype(get<1>(std::move(t))),
        char&&
    >);

    static_assert(std::is_same_v<
        decltype(get<2>(std::move(t))),
        double&&
    >);
}

TEST(TupleTest, GetWithConstRvalueTuple) {
    const tuple<int, char, double> t{42, 'a', 3.14};

    static_assert(std::is_same_v<
        decltype(get<0>(std::move(t))),
        const int&&
    >);
    
    static_assert(std::is_same_v<
        decltype(get<1>(std::move(t))),
        const char&&
    >);

    static_assert(std::is_same_v<
        decltype(get<2>(std::move(t))),
        const double&&
    >);
}

TEST(TupleTest, GetWithMoveOnlyObjects) {
    tuple<std::unique_ptr<int>> t{std::make_unique<int>(42)};
    
    auto ptr = get<0>(std::move(t));

    static_assert(std::is_same_v<
        decltype(get<0>(std::move(t))),
        std::unique_ptr<int>&&
    >);

    ASSERT_NE(ptr, nullptr);
    EXPECT_EQ(*ptr, 42);
    EXPECT_EQ(get<0>(t), nullptr);
}

TEST(TupleTest, GetWithReferenceElement) {
    int value = 42;
    tuple<int&> t{value};

    static_assert(std::is_same_v<
        decltype(get<0>(std::move(t))),
        int&
    >);

    get<0>(t) = 100;

    EXPECT_EQ(value, 100);
}

TEST(TupleTest, GetWithConstReferenceElement) {
    const int value = 42;
    tuple<const int&> t{value};

    static_assert(std::is_same_v<
        decltype(get<0>(t)),
        const int&
    >);

    EXPECT_EQ(value, 42);
}

TEST(TupleTest, ConcatWithEmptySet) {
    static_assert(std::is_same_v<
        concat<>::type,
        tuple<>
    >);
}

TEST(TupleTest, ConcatWithEmptyTuple) {
    static_assert(std::is_same_v<
        concat<tuple<>>::type,
        tuple<>
    >);
}

TEST(TupleTest, ConcatWithTuple) {
    static_assert(std::is_same_v<
        concat<tuple<int, char, double>>::type,
        tuple<int, char, double>
    >);
}

TEST(TupleTest, ConcatWithSeveralTuples) {
    static_assert(std::is_same_v<
        concat<tuple<int, char>, tuple<double>>::type,
        tuple<int, char, double>
    >);
}

TEST(TupleTest, ConcatWithSetOfTuples) {
    static_assert(std::is_same_v<
        concat<tuple<int, char>, tuple<double>, tuple<float, char>>::type,
        tuple<int, char, double, float, char>
    >);
}

TEST(TupleTest, ConcatWithEmptyAndNonEmptyTuples) {
    static_assert(std::is_same_v<
        concat<tuple<int, char>, tuple<>, tuple<float>, tuple<>>::type,
        tuple<int, char, float>
    >);
}

TEST(TupleTest, TupleCatWithNoArguments) {
    static_assert(std::is_same_v<
        decltype(tuple_cat()),
        tuple<>
    >);
}

TEST(TupleTest, TupleCatWithOneTuple) {
    tuple<int, char, double> t{5, 'a', 3.14};

    static_assert(std::is_same_v<
        decltype(tuple_cat(t)),
        tuple<int, char, double>
    >);

    auto result = tuple_cat(t);

    EXPECT_EQ(get<0>(result), 5);
    EXPECT_EQ(get<1>(result), 'a');
    EXPECT_DOUBLE_EQ(get<2>(result), 3.14);
}

TEST(TupleTest, TupleCatWithEmptyTuples) {
    static_assert(std::is_same_v<
        decltype(tuple_cat(tuple<>{}, tuple<>{}, tuple<>{})),
        tuple<>
    >);
}

TEST(TupleTest, TupleCatWithRvalueAndLValue) {
    tuple<int> t{5};
    tuple<std::unique_ptr<int>> t2{std::make_unique<int>(10)};

    static_assert(std::is_same_v<
        decltype(tuple_cat(t, std::move(t2))),
        tuple<int, std::unique_ptr<int>>
    >);

    auto res = tuple_cat(t, std::move(t2));

    static_assert(std::is_same_v<
        decltype(get<0>(res)),
        int&
    >);

    EXPECT_EQ(get<0>(std::move(res)), 5);

    static_assert(std::is_same_v<
        decltype(get<1>(res)),
        std::unique_ptr<int>&
    >);

    EXPECT_EQ(*get<1>(res), 10);
}

TEST(TupleTest, TupleCatWithMoveOnlyObjects) {
    tuple<std::unique_ptr<int>> t{std::make_unique<int>(5)};

    auto result = tuple_cat(std::move(t));
    ASSERT_NE(get<0>(result), nullptr);
    EXPECT_EQ(*get<0>(result), 5);
}

TEST(TupleTest, TupleCatPreservesReferences) {
    int x = 15;
    tuple<int&> t{x};

    double y = 3.145;

    tuple<double&> t2{y};

    static_assert(std::is_same_v<
        decltype(tuple_cat(t, t2)),
        tuple<int&, double&>
    >);

    auto res = tuple_cat(t, t2);

    auto& x1 = get<0>(res);
    x1 = 100;

    EXPECT_EQ(get<0>(res), 100);

    auto& y1 = get<1>(res);
    y1 = 5.15;

    EXPECT_DOUBLE_EQ(get<1>(res), 5.15);
}

TEST(TupleTest, TupleCatWithConstTuple) {
    const tuple<int, char> t{5, 'a'};

    static_assert(std::is_same_v<
        decltype(tuple_cat(t)),
        tuple<int, char>
    >);

    auto result = tuple_cat(t);

    static_assert(std::is_same_v<
        decltype(get<0>(result)),
        int&
    >);
}

TEST(TupleTest, TupleCatWithSeveralTuples) {
    tuple<int, char> t{5, 'a'};
    tuple<double, float> t2{5.15, 3.534f};
    tuple<int, std::unique_ptr<int>> t3{5, std::make_unique<int>(15)};
    tuple<char, double> t4{'a', 76.5};

    static_assert(std::is_same_v<
        decltype(tuple_cat(t, t2, std::move(t3), t4)),
        tuple<int, char, double, float, int, std::unique_ptr<int>, char, double>
    >);

    auto result = tuple_cat(t, t2, std::move(t3), t4);

    EXPECT_EQ(get<0>(result), 5);
    EXPECT_EQ(get<1>(result), 'a');
    EXPECT_DOUBLE_EQ(get<2>(result), 5.15);
    EXPECT_EQ(*get<5>(result), 15);
    EXPECT_DOUBLE_EQ(get<7>(result), 76.5);
}

TEST(TupleTest, TupleCatIsCallable) {
    static_assert(TupleCatCallable<tuple<int>&>);
    static_assert(TupleCatCallable<tuple<int>&&>);
    static_assert(TupleCatCallable<tuple<int>&, tuple<char>&>);

    static_assert(!TupleCatCallable<int>);
    static_assert(!TupleCatCallable<int, double>);
    static_assert(!TupleCatCallable<tuple<int>&, int>);
}

TEST(TupleTest, GetIsCallable) {
    static_assert(GetCallable<0, tuple<int>&>);
    static_assert(!GetCallable<1, tuple<int>&>);

    static_assert(GetCallable<0, const tuple<int>&>);
    static_assert(GetCallable<0, tuple<int>&&>);
    static_assert(GetCallable<0, const tuple<int>&&>);

    static_assert(!GetCallable<1, const tuple<int>&>);
}

TEST(TupleTest, MakeTupleCreatesCorrectTuple) {
    auto t = make_tuple(5, 'a', 3.14);

    static_assert(std::is_same_v<
        decltype(t),
        tuple<int, char, double>
    >);

    EXPECT_EQ(get<0>(t), 5);
    EXPECT_EQ(get<1>(t), 'a');
    EXPECT_DOUBLE_EQ(get<2>(t), 3.14);
}

TEST(TupleTest, MakeTupleWithMoveOnlyObjects) {
    auto t = data_structures::make_tuple(std::make_unique<int>(5));

    static_assert(std::is_same_v<
        decltype(t),
        tuple<std::unique_ptr<int>>
    >);

    auto ptr = get<0>(std::move(t));

    ASSERT_NE(ptr, nullptr);
    EXPECT_EQ(*ptr, 5);
}

TEST(TupleTest, MakeTupleRemoveCvRef) {
    const int value = 42;

    auto t = make_tuple(value);

    static_assert(std::is_same_v<
        decltype(t),
        tuple<int>
    >);
}

TEST(TupleTest, MakeTupleCopiesLvalue) {
    int value = 42;

    auto t = make_tuple(value);
    get<0>(t) = 100;

    EXPECT_EQ(value, 42);
    EXPECT_EQ(get<0>(t), 100);
}

TEST(TupleTest, TieStoresReferences) {
    int x = 10;
    double y = 3.14;

    auto t = tie(x, y);

    static_assert(std::is_same_v<
        decltype(t),
        tuple<int&, double&>
    >);

    get<0>(t) = 20;
    get<1>(t) = 5.5;

    EXPECT_EQ(x, 20);
    EXPECT_DOUBLE_EQ(y, 5.5);
}

TEST(TupleTest, TieWithConstReference) {
    const int x = 42;

    auto t = tie(x);

    static_assert(std::is_same_v<
        decltype(t),
        tuple<const int&>
    >);

    EXPECT_EQ(get<0>(t), 42);
}

TEST(TupleTest, StructuredBindings) {
    tuple<int, char, double> t{42, 'a', 3.14};

    auto [x, y, z] = t;

    EXPECT_EQ(x, 42);
    EXPECT_EQ(y, 'a');
    EXPECT_DOUBLE_EQ(z, 3.14);

    auto& [x1, y1, z1] = t;

    x1 = 100;

    EXPECT_EQ(get<0>(t), 100);

    int x2;
    char c;

    tie(x2, ignore, c) = tuple<int, double, char>{42, 3.14, 'a'};

    tuple<int, char> t2{42, 'a'};
    t2 = t2;
}

TEST(TupleTest, MoveAssignmentWithMoveOnlyTypes) {
    tuple<std::unique_ptr<int>> source{
        std::make_unique<int>(42)
    };

    tuple<std::unique_ptr<int>> destination{
        std::make_unique<int>(100)
    };

    destination = std::move(source);

    ASSERT_NE(get<0>(destination), nullptr);
    EXPECT_EQ(*get<0>(destination), 42);
    EXPECT_EQ(get<0>(source), nullptr);
}

TEST(TupleTest, MoveAssignmentWithTieAndIgnore) {
    std::unique_ptr<int> ptr;
    int value = 0;

    tuple<std::unique_ptr<int>, double> source{
        std::make_unique<int>(42),
        3.14
    };

    data_structures::tie(ptr, ignore) = std::move(source);

    ASSERT_NE(ptr, nullptr);
    EXPECT_EQ(*ptr, 42);
    EXPECT_EQ(value, 0);
}

TEST(TupleTest, AssignmentWithDIfficultTuples) {
    tuple<int, double> a{1, 2.0};
    tuple<int, char> b{3, 'a'};

    a = b;

    EXPECT_EQ(get<0>(a), 3);
    EXPECT_EQ(get<1>(a), 'a');

    static_assert(AssignableTuples<
        tuple<int, double>,
        tuple<int, char>&
    >);

    static_assert(AssignableTuples<
        tuple<int, double>,
        tuple<int, char>&&
    >);

    static_assert(!AssignableTuples<
        tuple<int, double>,
        tuple<std::string, int>&
    >);

    static_assert(!AssignableTuples<
        tuple<int, double>,
        tuple<int>&
    >);

    int x = 0;
    auto destination = tie(x, ignore);

    tuple<int, double> source{42, 3.14};

    destination = std::move(source);

    static_assert(std::is_same_v<
        decltype(destination),
        tuple<int&, data_structures::ignore_t>
    >);
}

TEST(TupleTest, DeductionGuide) {
    int x = 0;
    tuple t{x};

    static_assert(std::is_same_v<decltype(t), tuple<int>>);

    const int y = 42;

    tuple t2{y};
    tuple t3{42};

    static_assert(std::is_same_v<decltype(t2), tuple<int>>);
    static_assert(std::is_same_v<decltype(t3), tuple<int>>);

    auto ptr = std::make_unique<int>(42);
    tuple t4{std::move(ptr)};

    static_assert(std::is_same_v<
        decltype(t4),
        tuple<std::unique_ptr<int>>
    >);
}

TEST(TupleTest, Apply) {
    tuple<int, double> t{5, 3.14};
    auto result = apply([](int x, double y) {
        return x + y;
    }, t);

    EXPECT_DOUBLE_EQ(result, 8.14);

    tuple t2{std::make_unique<int>(42)};

    auto res2 = data_structures::apply([](std::unique_ptr<int> ptr) {
        return *ptr;
    }, std::move(t2));

    EXPECT_EQ(res2, 42);

    tuple<int> t3{42};

    apply([](int& x) {
        x = 100;
    }, t3);

    EXPECT_EQ(get<0>(t3), 100);
}

TEST(TupleTest, MakeFromTupleWithBaseConstructor) {
    tuple<int, double> values{10, 3.14};
    auto point = make_from_tuple<Point>(values);

    EXPECT_EQ(point.x, 10);
    EXPECT_DOUBLE_EQ(point.y, 3.14);
}

TEST(TupleTest, MakeFromTupleWithEmptyTuple) {
    tuple a;
    auto point = make_from_tuple<Point>(a);
}

TEST(TupleTest, MakeFromTupleWithConstTuple) {
    const tuple a{5, 3.14};
    auto point = make_from_tuple<Point>(a);

    EXPECT_EQ(point.x, 5);
    EXPECT_DOUBLE_EQ(point.y, 3.14);
}

TEST(TupleTest, MakeFromTupleWithMoveOnlyObjects) {
    tuple a{std::make_unique<int>(5)};
    auto point = data_structures::make_from_tuple<Point>(std::move(a));

    EXPECT_EQ(get<0>(a), nullptr);
    EXPECT_EQ(point.x, 5);
}

TEST(TupleTest, MakeFromTupleWithTemporaryTuple) {
    auto point = make_from_tuple<Point>(
        tuple<int, double>{10, 3.14}
    );

    EXPECT_EQ(point.x, 10);
    EXPECT_DOUBLE_EQ(point.y, 3.14);
}

TEST(TupleTest, MakeFromTupleWithReferences) {
    int x = 42;
    tuple<int&> t{x};

    auto wrapper = make_from_tuple<Wrapper>(t);

    wrapper.value = 100;

    EXPECT_EQ(x, 100);
}

TEST(TupleTest, ForEachWithBaseElements) {
    tuple t{10, 3.14, 'a'};

    int count = 0;

    for_each(t, [&](const auto&) {
        ++count;
    });

    EXPECT_EQ(count, 3);
}

TEST(TupleTest, ForEachWithConstTuple) {
    const tuple t{10, 3.14, 'a'};

    for_each(t, [](const auto& value) {
        static_assert(
            std::is_const_v<std::remove_reference_t<decltype(value)>>
        );
    });
}
TEST(TupleTest, ForEachWithChangeElements) {
    tuple t{1, 2};

    for_each(t, [](auto& value) {
        value *= 2;
    });

    EXPECT_EQ(get<0>(t), 2);
    EXPECT_EQ(get<1>(t), 4);
}

TEST(TupleTest, ForEachWithMoveOnlyObjects) {
    tuple t{std::make_unique<int>(5)};

    for_each(std::move(t), [](auto&& value) {
        auto ptr = std::move(value);
        EXPECT_EQ(value, nullptr);
        EXPECT_NE(ptr, nullptr);
    });
}

TEST(TupleTest, ForEachWithEmptyTuple) {
    tuple t;
    int count = 0;

    for_each(t, [&](auto&) {
        ++count;
    });

    EXPECT_EQ(count, 0);
}

TEST(TupleTest, EqualityWithDifferentComparableTypes) {
    tuple<int> a{10};
    tuple<double> b{10.0};

    EXPECT_TRUE(a == b);
}

TEST(TupleTest, EqualityWithEmptyTypes) {
    tuple<> a;
    tuple<> b;

    EXPECT_TRUE(a == b);
}

TEST(TupleTest, EqualityWithDifferentValues) {
    tuple a{10, 3.14};
    tuple b{10, 2.71};

    EXPECT_TRUE(a != b); 
}

TEST(TupleTest, EqualityWithDifferentSizes) {
    tuple a{10};
    tuple b{5, 3.14};

    static_assert(!EqComparable<decltype(a), decltype(b)>);
}

TEST(TupleTest, EqualityWithUncomparableTypes) {
    static_assert(!EqComparable<tuple<A>, tuple<B>>);
}

TEST(TupleTest, ComparisonWithTwoEmptyTuples) {
    tuple a;
    tuple b;

    EXPECT_EQ(a <=> b, std::strong_ordering::equal);
}

TEST(TupleTest, ComparisonWithOneElement) {
    tuple a{10};
    tuple b{20};

    EXPECT_EQ(b <=> a, std::strong_ordering::greater);
    EXPECT_EQ(a <=> b, std::strong_ordering::less);
    EXPECT_EQ(a <=> a, std::strong_ordering::equal);
}

TEST(TupleTest, ComparisonWithMultiplyElements) {
    tuple a{10, 20, 30};
    tuple b{10, 20, 40};

    EXPECT_EQ(a <=> b, std::strong_ordering::less);
}

TEST(TupleTest, LexicographicalComparison) {
    tuple a{10, 100, 100};
    tuple b{20, 1, 1};

    EXPECT_EQ(a <=> b, std::strong_ordering::less);
}

TEST(TupleTest, ComparisonWithDifferentElementTypes) {
    tuple a{10, 3.14};
    tuple b{10.0, 3.15};

    EXPECT_EQ(a <=> b, std::partial_ordering::less);
}

TEST(TupleTest, ComparisonWithNaN) {
    tuple a{std::numeric_limits<double>::quiet_NaN(), 10};
    tuple b{1.0, 20};

    EXPECT_EQ(a <=> b, std::partial_ordering::unordered);
}
