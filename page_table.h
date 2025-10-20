#include <vector>
#include "page_node.h"
using namespace std;
#ifndef PAGETABLE_H
#define PAGETABLE_H

class PageTable
{
public:
    PageTable(vector <int> entryCount);
    int levelCount;
    int currFrameNum;
    vector<int> BitMaskArr;
    vector<int> ShiftArr;
    vector<int> entryCount;
    PageNode *root;
private:
    void createMasks(int hexAddr);
    void createShifts();
    void createEntryCount();
};
#endif
