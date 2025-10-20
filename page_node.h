using namespace std;
class PageTable;
#ifndef PAGENODE_H
#define PAGENODE_H
class PageNode
{
    public:
        PageNode(int depth,int levelSize);
        PageTable *PageTablePtr;
        int depth;
        PageNode **nextLevel;
};
#endif