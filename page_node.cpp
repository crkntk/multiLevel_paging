#include "page_node.h"
#include "page_table.h"
#include "map.h"
PageNode::PageNode(PageTable* pageTablePtr,int depth,int levelSize){
this->PageTablePtr = PageTablePtr;
this->depth = depth;
if(depth < pageTablePtr->tableDepth){
    this->nextLevel = new PageNode*[levelSize];
    for(int i = 0; i<levelSize; i++){
            (this->nextLevel)[i] = nullptr;
}
}
else{
    this->leafMapArr = new Map*[levelSize];
    for(int i = 0; i<levelSize; i++){
        this->leafMapArr[i] = new Map();
    }
}
}
Map *PageNode::searchMappedPfn(unsigned int virtualAddress){
    int levelMask = (this->PageTablePtr->BitMaskArr).at(this->depth);
    unsigned int maskedAddr = virtualAddress & levelMask;
    int levelShift = (this->PageTablePtr->ShiftArr).at(this->depth);
    unsigned int shiftedAddress = maskedAddr >> levelShift;

    int tableDepth = (this->PageTablePtr->tableDepth);
    if(this->depth < tableDepth ){

    PageNode* targetNode = (this->nextLevel)[shiftedAddress];

    if(targetNode != nullptr){
        return targetNode->searchMappedPfn(virtualAddress);
    }
    else{
        return nullptr;
    }

}
else{
Map* targetMap = (this->leafMapArr)[shiftedAddress];
   if(targetMap->frame > 0){
        return targetMap;
    }
    else{
        return nullptr;
    }
}
}
void PageNode::insertMapForVpn2Pfn (unsigned int virtualAddress, int frame){

}