#include <gtest/gtest.h>
#include "../include/list.hpp"

struct Item {
    int key;
    int order;

    Item(int k, int o) : key(k), order(o) {}
};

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
