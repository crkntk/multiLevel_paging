#include "page_node.h"


PageNode::PageNode(PageTable* PageTablePtr,int depth,int levelSize){
this->PageTablePtr = PageTablePtr;
this->depth = depth;
this->nextLevel = new PageNode*[levelSize];
for(int i = 0; i<levelSize; i++){
    (this->nextLevel)[i] = nullptr;
}
}
Map *PageNode::searchMappedPfn(unsigned int virtualAddress){
    int levelMask = this->PageTablePtr->
}
void PageNode::insertMapForVpn2Pfn (unsigned int virtualAddress, int frame){

}