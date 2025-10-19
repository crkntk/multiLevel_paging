#include "page_table.h"
using namespace std;
#ifndef PAGENODE_H
#define PAGENODE_H
class PageNode
{
    PageNode();
    PageTable *PageTablePtr;
    int Depth;
    PageNode **nextLevel;
};
#endif