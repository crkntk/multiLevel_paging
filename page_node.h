#include "page_table.h"
using namespace std;
#ifndef PAGENODE_H
#define PAGENODE_H
class PageNode
{
    PageNode(int depth,int levelSize);
    PageTable *PageTablePtr;
    int depth;
    PageNode **nextLevel;
};
#endif