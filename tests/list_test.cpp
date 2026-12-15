#include "../include/list.hpp"

#include <iostream>
#include <sstream>
#include <vector>

int main()
{
    list<int> l{1, 2, 3, 4, 5};
    auto first = std::next(l.begin());
    auto last = std::next(first, 3);

    l.splice(l.end(), l, first, last);
    // 1 5 2 3 4
	for (auto it = l.begin(); it != l.end(); ++it)
		std::cout << *it << "\n";
}
