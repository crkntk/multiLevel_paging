#include <vector>
#include "page_node.h"
#include "map.h"
using namespace std;
#ifndef PAGETABLE_H
#define PAGETABLE_H

class PageTable
{
public:
    PageTable(vector<int> bitsPerLevel, int bitSystem, int tableDepth);
    int levelCount;
    int currFrameNum;
    int tableDepth;
    int offset;
    int bitSystem;
    unsigned int fullVpnMask;
    vector<int> BitMaskArr;
    vector<int> ShiftArr;
    vector<int> entryCount;
    PageNode *root;
    Map *searchMappedPfn(unsigned int virtualAddress);
    void insertMapForVpn2Pfn(unsigned int virtualAddress, int frame);
    unsigned int extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift);
    unsigned int extractOffsetFromVirtualAddress(unsigned int virtualAddress);
    int countTableEntries(PageNode *parent);

private:
    void createMasks(vector<int> bitsPerLevel);
    void createShifts(vector<int> bitsPerLevel);
    void createEntryCount(vector<int> bitsPerLevel);
    void createTableArrays(vector<int> bitsPerLevel);
};
#endif
