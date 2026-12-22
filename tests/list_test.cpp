#include <cmath>
#include <gtest/gtest.h>
#include <iterator>
#include <list>
#include <memory>
#include <vector>
#include "data_structures/list.hpp"

using data_structures::list;

struct MergeItem {
    int key;
    int order;

    MergeItem(int k, int o) : key(k), order(o) {}
};

struct Item {
    int key;
    int order;

    Item(int k, int o) : key(k), order(o) {}
};

template<typename T>
void expectListsEqual(const list<T>& actual, const std::list<T>& expected) {
    ASSERT_EQ(actual.size(), expected.size());

    auto it1 = actual.begin();
    auto it2 = expected.begin();

    for (;it1 != actual.end(); ++it1, ++it2)
        EXPECT_EQ(*it1, *it2);
}

TEST(ListTest, SortIsStable) {
    list<Item> lst;

    lst.emplace_back(2, 0);
    lst.emplace_back(1, 1);
    lst.emplace_back(2, 2);
    lst.emplace_back(1, 3);
    lst.emplace_back(2, 4);

    lst.sort([](const Item& a, const Item& b) {
        return a.key < b.key;
    });

    auto it = lst.begin();

    EXPECT_EQ(it->key, 1);
    EXPECT_EQ(it->order, 1);
    ++it;

    EXPECT_EQ(it->key, 1);
    EXPECT_EQ(it->order, 3);
    ++it;

    EXPECT_EQ(it->key, 2);
    EXPECT_EQ(it->order, 0);
    ++it;

    EXPECT_EQ(it->key, 2);
    EXPECT_EQ(it->order, 2);
    ++it;

    EXPECT_EQ(it->key, 2);
    EXPECT_EQ(it->order, 4);
}

TEST(ListTest, SortPreservesIterators) {
    list<int> lst{5, 2, 4, 1, 3};

    auto it = lst.begin();
    ++it;

    int* address = &(*it);
    int value = *it;

    lst.sort();

    EXPECT_EQ(&(*it), address);
    EXPECT_EQ(*it, value);
}

TEST(ListTest, SupportsMoveOnlyTypes) {
    list<std::unique_ptr<int>> lst;

    lst.push_back(std::make_unique<int>(10));
    lst.push_back(std::make_unique<int>(20));
    lst.push_back(std::make_unique<int>(30));

    EXPECT_EQ(*lst.front(), 10);
    EXPECT_EQ(*lst.back(), 30);

    auto it = lst.begin();
    ++it;

    EXPECT_EQ(**it, 20);
}

TEST(ListTest, SpliceWholeList) {
    list<int> actual{1, 2, 3};
    list<int> actualOther{4, 5, 6};

    std::list<int> expected{1, 2, 3};
    std::list<int> expectedOther{4, 5, 6};

    actual.splice(actual.end(), actualOther);
    expected.splice(expected.end(), expectedOther);

    expectListsEqual(actual, expected);
    expectListsEqual(actualOther, expectedOther);

    EXPECT_TRUE(actualOther.empty());
}

TEST(ListTest, SpliceSingleElement) {
    list<int> actual{1, 2, 3, 4};
    list<int> actualOther{5, 6, 7};

    std::list<int> expected{1, 2, 3, 4};
    std::list<int> expectedOther{5, 6, 7};

    auto actualIt = actualOther.begin();
    ++actualIt;

    auto expectedIt = expectedOther.begin();
    ++expectedIt;

    actual.splice(actual.begin(), actualOther, actualIt);
    expected.splice(expected.begin(), expectedOther, expectedIt);

    expectListsEqual(actual, expected);
    expectListsEqual(actualOther, expectedOther);
}

TEST(ListTest, SpliceRange) {
    list<int> actual{1, 2, 3, 4};
    list<int> actualOther{5, 6, 7, 8};

    std::list<int> expected{1, 2, 3, 4};
    std::list<int> expectedOther{5, 6, 7, 8};

    auto actualFirst = actualOther.begin();
    ++actualFirst;

    auto actualLast = actualFirst;
    std::advance(actualLast, 2);

    auto expectedFirst = expectedOther.begin();
    ++expectedFirst;

    auto expectedLast = expectedFirst;
    std::advance(expectedLast, 2);

    actual.splice(actual.begin(), actualOther, actualFirst, actualLast);
    expected.splice(expected.begin(), expectedOther, expectedFirst, expectedLast);

    expectListsEqual(actual, expected);
    expectListsEqual(actualOther, expectedOther);
}

TEST(ListTest, SpliceSingleElementWithinSameList) {
    list<int> actual{1, 2, 3, 4};
    std::list<int> expected{1, 2, 3, 4};

    auto actualIt = actual.begin();
    ++actualIt;

    auto expectedIt = expected.begin();
    ++expectedIt;

    actual.splice(actual.end(), actual, actualIt);
    expected.splice(expected.end(), expected, expectedIt);

    expectListsEqual(actual, expected);
}

TEST(ListTest, SpliceRangeWithinSameList) {
    list<int> actual{1, 2, 3, 4, 5};
    std::list<int> expected{1, 2, 3, 4, 5};

    auto actualFirst = actual.begin();
    ++actualFirst;

    auto actualLast = actualFirst;
    std::advance(actualLast, 2);

    auto expectedFirst = expected.begin();
    ++expectedFirst;

    auto expectedLast = expectedFirst;
    std::advance(expectedLast, 2);

    actual.splice(actual.end(), actual, actualFirst, actualLast);
    expected.splice(expected.end(), expected, expectedFirst, expectedLast);

    expectListsEqual(actual, expected);
}
TEST(ListTest, SpliceEmptyRange) {
    list<int> actual{1, 2, 3};
    list<int> other{4, 5, 6};

    auto first = other.begin();
    
    actual.splice(actual.end(), other, first, first);

    EXPECT_EQ(actual.size(), 3);
    EXPECT_EQ(other.size(), 3);
}

TEST(ListTest, SplicePreservesIterators) {
    list<int> actual{1, 2, 3};
    list<int> other{4, 5, 6};

    auto it = other.begin();
    ++it;

    int* address = &(*it);

    actual.splice(actual.end(), other, it);

    EXPECT_EQ(&(*it), address);
    EXPECT_EQ(*it, 5);
}

TEST(ListTest, Merge) {
    list<int> actual{1, 3, 5, 7};
    list<int> other{2, 4, 6, 7};

    std::list<int> expected{1, 3, 5, 7};
    std::list<int> expectedOther{2, 4, 6, 7};

    actual.merge(other);
    expected.merge(expectedOther);

    expectListsEqual(actual, expected);
    expectListsEqual(other, expectedOther);

    EXPECT_TRUE(other.empty());
}

TEST(ListTest, MergeWithDuplicates) {
    list<int> actual{1, 2, 2, 5};
    list<int> other{2, 3, 4, 5};

    std::list<int> expected{1, 2, 2, 5};
    std::list<int> expectedOther{2, 3, 4, 5};

    actual.merge(other);
    expected.merge(expectedOther);

    expectListsEqual(actual, expected);
    expectListsEqual(other, expectedOther);
}

TEST(ListTest, MergeWithComparator) {
    list<int> actual{9, 7, 5, 3};
    list<int> other{8, 6, 4, 2};

    std::list<int> expected{9, 7, 5, 3};
    std::list<int> expectedOther{8, 6, 4, 2};

    auto comp = [](int a, int b) {
        return a > b;
    };

    actual.merge(other, comp);
    expected.merge(expectedOther, comp);

    expectListsEqual(actual, expected);
    expectListsEqual(other, expectedOther);
}

TEST(ListTest, MergeEmptyList) {
    list<int> actual{1, 2, 3};
    list<int> other;

    actual.merge(other);

    expectListsEqual(actual, std::list<int>{1, 2, 3});
    EXPECT_TRUE(other.empty());
}

TEST(ListTest, MergeIsStable) {
    list<MergeItem> actual;
    actual.emplace_back(1, 0);
    actual.emplace_back(2, 1);

    list<MergeItem> other;
    other.emplace_back(1, 2);
    other.emplace_back(2, 3);

    actual.merge(other, [](const MergeItem& a, const MergeItem& b) {
        return a.key < b.key;
    });

    auto it = actual.begin();

    EXPECT_EQ(it->order, 0);
    ++it;
    EXPECT_EQ(it->order, 2);
    ++it;
    EXPECT_EQ(it->order, 1);
    ++it;
    EXPECT_EQ(it->order, 3);

    EXPECT_TRUE(other.empty());
}

TEST(ListTest, MergePreservesIterators) {
    list<int> actual{1, 3, 5};
    list<int> other{2, 4, 6};

    auto it = other.begin();
    ++it;

    int* address = &(*it);

    actual.merge(other);

    EXPECT_EQ(&(*it), address);
    EXPECT_EQ(*it, 4);
}

TEST(ListTest, SortMatchesStdList) {
    std::vector<std::vector<int>> testCases{
        {},
        {1},
        {5, 4, 3, 2, 1},
        {1, 2, 3, 4, 5},
        {3, 1, 3, 2, 1, 5, 4},
        {7, 7, 7, 7},
        {-5, 3, -1, 0, 8, -10}
    };

    for (const auto& values : testCases) {
        list<int> actual;
        std::list<int> expected(values.begin(), values.end());

        for (int value : values)
            actual.push_back(value);

        actual.sort();
        expected.sort();

        expectListsEqual(actual, expected);
    }
}

TEST(ListTest, SortWithComparatorMatchesStdList) {
    list<int> actual{5, 1, 8, 3, 2, 9, 4};
    std::list<int> expected{5, 1, 8, 3, 2, 9, 4};

    auto comp = [](int a, int b) {
        return a > b;
    };

    actual.sort(comp);
    expected.sort(comp);

    expectListsEqual(actual, expected);
}

TEST(ListTest, SortSupportMoveOnlyTypes) {
    list<std::unique_ptr<int>> actual;

    actual.push_back(std::make_unique<int>(5));
    actual.push_back(std::make_unique<int>(1));
    actual.push_back(std::make_unique<int>(3));

    actual.sort([](const auto& a, const auto& b) {
        return *a < *b;
    });

    auto it = actual.begin();

    EXPECT_EQ(**it++, 1);
    EXPECT_EQ(**it++, 3);
    EXPECT_EQ(**it++, 5);
    EXPECT_EQ(it, actual.end());
}

TEST(ListTest, CopyConstructor) {
    list<int> original{1, 2, 3};
    list<int> copy(original);

    expectListsEqual(copy, std::list<int>{1, 2, 3});

    copy.push_back(4);

    expectListsEqual(original, std::list<int>{1, 2, 3});
    expectListsEqual(copy, std::list<int>{1, 2, 3, 4});
}

TEST(ListTest, MoveConstructor) {
    list<int> original{1, 2, 3};
    list<int> moved(std::move(original));

    expectListsEqual(moved, std::list<int>{1, 2, 3});
    EXPECT_TRUE(original.empty());
}

TEST(ListTest, CopyAssignment) {
    list<int> original{1, 2, 3};
    list<int> copy{4, 5};

    copy = original;

    expectListsEqual(copy, std::list<int>{1, 2, 3});
    expectListsEqual(original, std::list<int>{1, 2, 3});
}

TEST(ListTest, MoveAssignment) {
    list<int> original{1, 2, 3};
    list<int> moved{4, 5, 6};

    moved = std::move(original);

    expectListsEqual(moved, std::list<int>{1, 2, 3});
    EXPECT_TRUE(original.empty());
}

TEST(ListTest, SelfAssignment) {
    list<int> actual{1, 2, 3};
    
    actual = actual;

    expectListsEqual(actual, std::list<int>{1, 2, 3});
}

TEST(ListTest, SelfMoveAssignment) {
    list<int> actual{1, 2, 3};
    
    actual = std::move(actual);

    expectListsEqual(actual, std::list<int>{1, 2, 3});
}

TEST(ListTest, UseMovedFromList) {
    list<int> original{1, 2, 3};
    list<int> moved(std::move(original));

    EXPECT_TRUE(original.empty());

    original.push_back(10);
    original.push_back(20);

    expectListsEqual(original, std::list<int>{10, 20});
    expectListsEqual(moved, std::list<int>{1, 2, 3});
}

TEST(ListTest, MoveEmptyList) {
    list<int> original;
    list<int> moved(std::move(original));

    EXPECT_TRUE(original.empty());
    EXPECT_TRUE(moved.empty());

    moved.push_back(42);

    EXPECT_EQ(moved.front(), 42);
}

TEST(ListTest, Resize) {
    list<int> actual{1, 2, 3};
    std::list<int> expected{1, 2, 3};

    actual.resize(5, 10);
    expected.resize(5, 10);

    expectListsEqual(actual, expected);

    actual.resize(2);
    expected.resize(2);

    expectListsEqual(actual, expected);
}

TEST(ListTest, Remove) {
    list<int> actual{1, 2, 3, 2, 4, 2, 5};
    std::list<int> expected{1, 2, 3, 2, 4, 2, 5};

    actual.remove(2);
    expected.remove(2);

    expectListsEqual(actual, expected);
}

TEST(ListTest, RemoveIf) {
    list<int> actual{1, 2, 3, 4, 5, 6};
    std::list<int> expected{1, 2, 3, 4, 5, 6};

    auto pred = [](int value) {
        return value % 2 == 0;
    };

    actual.remove_if(pred);
    expected.remove_if(pred);

    expectListsEqual(actual, expected);
}

TEST(ListTest, Unique) {
    list<int> actual{1, 1, 2, 2, 3, 1, 1};
    std::list<int> expected{1, 1, 2, 2, 3, 1, 1};
    
    actual.unique();
    expected.unique();

    expectListsEqual(actual, expected);
}

TEST(ListTest, UniqueWithPredicate) {
    list<int> actual{1, 3, 2, 4, 5, 7};
    std::list<int> expected{1, 3, 2, 4, 5, 7};

    auto pred = [](int a, int b) {
        return a % 2 == b % 2;
    };
    
    actual.unique(pred);
    expected.unique(pred);

    expectListsEqual(actual, expected);
}

TEST(ListTest, Reverse) {
    list<int> actual{1, 2, 3, 4, 5};
    std::list<int> expected{1, 2, 3, 4, 5};

    actual.reverse();
    expected.reverse();

    expectListsEqual(actual, expected);

    actual.reverse();
    expected.reverse();

    expectListsEqual(actual, expected);
}

TEST(ListTest, Assign) {
    list<int> actual{1, 2, 3, 4};

    actual.assign(3, 10);

    expectListsEqual(actual, std::list<int>{10, 10, 10});

    std::vector<int> values{5, 6, 7};
    actual.assign(values.begin(), values.end());

    expectListsEqual(actual, std::list<int>{5, 6, 7});
}

TEST(ListTest, Insert) {
    list<int> actual{1, 3, 4};
    std::list<int> expected{1, 3, 4};

    auto actualIt = actual.begin();
    ++actualIt;

    auto expectedIt = expected.begin();
    ++expectedIt;
    
    actual.insert(actualIt, 2);
    expected.insert(expectedIt, 2);

    expectListsEqual(actual, expected);
}

TEST(ListTest, EraseSingleElement) {
    list<int> actual{1, 2, 3, 4};
    std::list<int> expected{1, 2, 3, 4};

    auto actualIt = actual.begin();
    ++actualIt;

    auto expectedIt = expected.begin();
    ++expectedIt;

    actual.erase(actualIt);
    expected.erase(expectedIt);

    expectListsEqual(actual, expected);
}

TEST(ListTest, EraseRange) {
    list<int> actual{1, 2, 3, 4, 5};
    std::list<int> expected{1, 2, 3, 4, 5};

    auto actualFirst = actual.begin();
    ++actualFirst;

    auto actualLast = actualFirst;
    std::advance(actualLast, 3);

    auto expectedFirst = expected.begin();
    ++expectedFirst;

    auto expectedLast = expectedFirst;
    std::advance(expectedLast, 3);

    actual.erase(actualFirst, actualLast);
    expected.erase(expectedFirst, expectedLast);

    expectListsEqual(actual, expected);
}
