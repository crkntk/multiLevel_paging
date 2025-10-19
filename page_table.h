#include <vector>
#include "page_node.h"
using namespace std;
#ifndef PAGETABLE_H
#define PAGETABLE_H

class PageTable
{
public:
    PageTable();
    int levelCount;
    vector<int> BitMaskArr;
    vector<int> ShiftArr;
    vector<int> entryCount;
    PageNode *root;
};
#endif
