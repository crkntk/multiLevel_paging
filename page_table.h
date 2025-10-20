#include <vector>
#include "page_node.h"
using namespace std;
#ifndef PAGETABLE_H
#define PAGETABLE_H

class PageTable
{
public:
    PageTable(vector <int> bitsPerLevel,int bitSystem);
    int levelCount;
    int currFrameNum;
    vector<int> BitMaskArr;
    vector<int> ShiftArr;
    vector<int> entryCount;
    PageNode *root;
private:
    void createMasks(vector <int> bitsPerLevel);
    void createShifts(vector <int> bitsPerLevel);
    void createEntryCount(vector <int> bitsPerLevel);
    void createTableArrays(vector <int> bitsPerLevel);
    int offset;
    int bitSystem;
};
#endif
