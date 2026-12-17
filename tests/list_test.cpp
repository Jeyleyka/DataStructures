#include "../include/list.hpp"

#include <functional>
#include <iostream>
#include <sstream>
#include <vector>

int main()
{
    list<int> l{1, 9, 7, 5, 3};
    list<int> l2{2, 4, 6, 8};
    l.sort(std::greater<int>{});

    std::cout << "\nResult:\n";
	for (auto it = l.begin(); it != l.end(); ++it)
		std::cout << *it << "\n";
}
