#include "page_node.h"
#include "page_table.h"
#include "map.h"
PageNode::PageNode(PageTable *pageTablePtr, int depth, int levelSize)
{
    /*
    This is a constructor for our page node using the page table pointer to point back to our page tables
    depth if the current depth of the node to be created
    levelSize is the size of the children array allocated for the current level
    */
    this->PageTablePtr = pageTablePtr;//node points back to the page table
    this->depth = depth; //depth of current node
    if (depth < pageTablePtr->tableDepth)
    {
        //This branch is to allocate the children for non leafnodes
        this->nextLevel = new PageNode *[levelSize]; //allocate the array of pagenodes for the children of given level size
        for (int i = 0; i < levelSize; i++)
        {
        //This loop instantiates all the children in the next level array we created earlier
            (this->nextLevel)[i] = nullptr;
        }
        //instantiate the unused leafMappArr since its not a leafnode
        this->leafMapArr = nullptr;
    }
    else
    {
        //This branch is to instantiate leaf nodes
        this->leafMapArr = new Map *[levelSize]; //Create the map array for the leaf node of levelSize
        for (int i = 0; i < levelSize; i++)
        {
            //Instantiate a map object for each level array
            this->leafMapArr[i] = new Map(); //map will instantiate attribute frame to -1 for invalid frames
        }
        //Instantiate the unuused array nextLevel since its a leaf node
        this->nextLevel = nullptr;
    }
}
Map *PageNode::searchMappedPfn(unsigned int virtualAddress)
{
    /*
    Search the page table tree
    */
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