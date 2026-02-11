#include <iostream>
#include "MiniVector .h"
int main() {
	qeqe::vec<std::string> a;
	a.push_back("e");
	a.push_back("qeqe");
	a.push_back("qe");
	a.rsort();
	for (auto& i : a)
	{
		std::cout << i << " ";
	}
	return 0;
}