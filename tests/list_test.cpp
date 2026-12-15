#include "../include/list.hpp"

#include <iostream>
#include <sstream>
#include <vector>

int main()
{
	list<int> l{1, 2, 3, 4, 5};
    l.erase(l.begin();

	for (auto it = l.begin(); it != l.end(); ++it)
		std::cout << *it << "\n";
}
