#include "map.h"
using namespace std;
class PageTable;
#ifndef PAGENODE_H
#define PAGENODE_H
class PageNode
{
    public:
        PageNode(PageTable* PageTablePtr,int depth,int levelSize);
        PageTable *PageTablePtr;
        int depth;
        PageNode **nextLevel;
        Map * searchMappedPfn(unsigned int virtualAddress);
        void insertMapForVpn2Pfn (unsigned int virtualAddress, int frame);
};
#endif