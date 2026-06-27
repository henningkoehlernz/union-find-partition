#include "ufpartition.h"
#include <cstdint>

using namespace std;

int main()
{
    ufpartition<uint16_t> ufp(9);
    cout << ufp << endl;
    ufp.add();
    cout << ufp << endl;
    for (size_t i = 0; i < 6; i++)
    {
        uint16_t a = rand() % ufp.size();
        uint16_t b = rand() % ufp.size();
        ufp.merge(a, b);
        cout << "after merging " << a << " and " << b << ": " << ufp << endl;
    }
    for (uint16_t i = 0; i < ufp.size(); i++)
    {
        uint16_t e = ufp.find(i);
        cout << i << " belongs to [" << e;
        while ((e = ufp.next(e)))
            cout << ',' << e;
        cout << ']' << endl;
    }
    ufp.add();
}
