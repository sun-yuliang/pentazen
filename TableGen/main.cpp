#include <iostream>

#include "line.h"

using std::cout;
using std::endl;

int main()
{
    Line line;
    line.init("b001111100b");

    cout << line.num_of(C5) << endl;

    return 0;
}
