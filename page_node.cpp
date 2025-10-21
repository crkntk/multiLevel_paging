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
    
    PageNode* targetNode = (this->nextLevel)[shiftedAddress];
    int tableDepth = (this->PageTablePtr->tableDepth);

    if(targetNode != nullptr && this->depth < tableDepth ){

    }
    else if(targetNode->leafMapArr != nullptr && (targetNode->leafMapArr)[] ){
        return nullptr;
    }
    else if(this->){

    }
}
void PageNode::insertMapForVpn2Pfn (unsigned int virtualAddress, int frame){

}