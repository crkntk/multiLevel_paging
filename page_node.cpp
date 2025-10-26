#include "page_node.h"
#include "page_table.h"
#include "map.h"
PageNode::PageNode(PageTable *pageTablePtr, int depth, int levelSize)
{
    this->PageTablePtr = pageTablePtr;
    this->depth = depth;
    if (depth < pageTablePtr->tableDepth)
    {
        this->nextLevel = new PageNode *[levelSize];
        for (int i = 0; i < levelSize; i++)
        {
            (this->nextLevel)[i] = nullptr;
        }
        this->leafMapArr = nullptr;
    }
    else
    {
        this->leafMapArr = new Map *[levelSize];
        for (int i = 0; i < levelSize; i++)
        {
            this->leafMapArr[i] = new Map();
        }
        this->nextLevel = nullptr;
    }
}
Map *PageNode::searchMappedPfn(unsigned int virtualAddress)
{
    int levelMask = (this->PageTablePtr->BitMaskArr).at(this->depth);
    int levelShift = (this->PageTablePtr->ShiftArr).at(this->depth);
    unsigned int shiftedAddress = this->extractVPNFromVirtualAddress(virtualAddress, levelMask, levelShift);

    int tableDepth = (this->PageTablePtr->tableDepth);
    if (this->depth < tableDepth)
    {

        PageNode *targetNode = (this->nextLevel)[shiftedAddress];

        if (targetNode != nullptr)
        {
            return targetNode->searchMappedPfn(virtualAddress);
        }
        else
        {
            return nullptr;
        }
    }
    else
    {
        Map *targetMap = (this->leafMapArr)[shiftedAddress];
        if (targetMap && targetMap->frame >= 0)
        {
            return targetMap;
        }
        else
        {
            return nullptr;
        }
    }
}
void PageNode::insertMapForVpn2Pfn(unsigned int virtualAddress, int frame)
{
    int levelMask = (this->PageTablePtr->BitMaskArr).at(this->depth);
    int levelShift = (this->PageTablePtr->ShiftArr).at(this->depth);
    unsigned int shiftedAddress = this->extractVPNFromVirtualAddress(virtualAddress, levelMask, levelShift);

    int tableDepth = (this->PageTablePtr->tableDepth);
    if (this->depth < tableDepth)
    {

        PageNode *targetNode = (this->nextLevel)[shiftedAddress];

        if (targetNode != nullptr)
        {
            return targetNode->insertMapForVpn2Pfn(virtualAddress, frame);
        }
        else
        {
            int nextLevelDepth = this->depth + 1;
            int nextLevelCount = (this->PageTablePtr->entryCount).at(nextLevelDepth);
            (this->nextLevel)[shiftedAddress] = new PageNode(this->PageTablePtr, nextLevelDepth, nextLevelCount);
            return ((this->nextLevel)[shiftedAddress])->insertMapForVpn2Pfn(virtualAddress, frame);
        }
    }
    else
    {
        Map *targetMap = (this->leafMapArr)[shiftedAddress];
        targetMap->frame = frame;
    }
}

unsigned int PageNode::extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift)
{
    unsigned int maskedAddr = virtualAddress & mask;
    unsigned int shiftedAddress = maskedAddr >> shift;
    return shiftedAddress;
}