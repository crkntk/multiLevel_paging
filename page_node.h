#include "map.h"
using namespace std;
class PageTable;
#ifndef PAGENODE_H
#define PAGENODE_H
class PageNode
{
public:
    PageNode(PageTable *pageTablePtr, int depth, int levelSize);
    PageTable *PageTablePtr;
    Map **leafMapArr;
    int depth;
    PageNode **nextLevel;
    Map *searchMappedPfn(unsigned int virtualAddress);
    void insertMapForVpn2Pfn(unsigned int virtualAddress, int frame);
    static unsigned int extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift);
};
#endif