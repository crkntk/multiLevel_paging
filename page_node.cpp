// Name: Carlos Reyes REDID: 131068259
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
    This function masks and shifts our virtual address and searches the current node for the 
    current level page number. Checks if we are in treen node or tree leaf node by using the table depth value
    */
    //Get current level mask and shift from our pointer to our page table
    int levelMask = (this->PageTablePtr->BitMaskArr).at(this->depth);
    int levelShift = (this->PageTablePtr->ShiftArr).at(this->depth);
    unsigned int shiftedAddress = this->extractVPNFromVirtualAddress(virtualAddress, levelMask, levelShift);//function to extract the page number at this level with given mask and shift
    int tableDepth = (this->PageTablePtr->tableDepth);  // Get depth of table
    if (this->depth < tableDepth)
    {
        //This branch is to search non leaf nodes. We check the depth of the tree to verify
        PageNode *targetNode = (this->nextLevel)[shiftedAddress]; //We access our children array of pointer for our page number
        if (targetNode != nullptr)
        {
            //branch if a node is found in our children then we recursively call the found node on the next level
            return targetNode->searchMappedPfn(virtualAddress);
        }
        else
        {
            //no children with the page number is found so we return a null pointer
            return nullptr;
        }
    }
    else
    {
        //This branch is for a leaf node we are at the end of our tree depth
        Map *targetMap = (this->leafMapArr)[shiftedAddress]; //look for page number in the leaf map object array
        if (targetMap && targetMap->frame >= 0)
        {
        //since our map is based on invalid = -1 and valid >=0 then this is the branch for a valid map that is allocated. Safeguard check for a null object
            return targetMap;
        }
        else
        {
            //If we dont find the map as valid we will return null pointer
            return nullptr;
        }
    }
}
void PageNode::insertMapForVpn2Pfn(unsigned int virtualAddress, int frame)
{
    /*
    This function shifts and masks and inserts the page number for this level
    */
    int levelMask = (this->PageTablePtr->BitMaskArr).at(this->depth); //get mask for this level of page tree
    int levelShift = (this->PageTablePtr->ShiftArr).at(this->depth); //get shift for this level of page tree
    unsigned int shiftedAddress = this->extractVPNFromVirtualAddress(virtualAddress, levelMask, levelShift); //function to extract page number for this level with mask and shift for this level
    int tableDepth = (this->PageTablePtr->tableDepth); //get table depth
    if (this->depth < tableDepth)
    {
        //This checks if we are at a leaf node or at a page node not at the end
        //this branch is for non leaf node
        PageNode *targetNode = (this->nextLevel)[shiftedAddress]; //Get the child for this level with extracted page number
        if (targetNode != nullptr)
        {
            //Branch for when the page number is already in the children. We call insert on that node instead of creating a new one
            return targetNode->insertMapForVpn2Pfn(virtualAddress, frame);
        }
        else
        {
            //Branch for when we need to create a new childe node in that array since its a null pointer in this case
            int nextLevelDepth = this->depth + 1; //calculate next level of treee
            int nextLevelCount = (this->PageTablePtr->entryCount).at(nextLevelDepth);//Get the size of the children of the next level
            (this->nextLevel)[shiftedAddress] = new PageNode(this->PageTablePtr, nextLevelDepth, nextLevelCount);//We instantiate and assign our current nodes child in its next level array
            return ((this->nextLevel)[shiftedAddress])->insertMapForVpn2Pfn(virtualAddress, frame); //We move to the next level of the inserted node
        }
    }
    else
    {
        //This branch is for if we are at the leaf node of our page table
        //Since our Map array is completely instantiated with valid and invalid flags all we need to do is assigne the frame to the map object
        Map *targetMap = (this->leafMapArr)[shiftedAddress]; //Get map object from the nodes map objects array with the page number
        targetMap->frame = frame; //Assign the frame number we in our map object frame number
    }
}

unsigned int PageNode::extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift)
{
    /*
    This function extract a virtual page number from the input virtualAddress using the inputs mask and shift
    */
    unsigned int maskedAddr = virtualAddress & mask; // We bitwise and the bits we want on the virtual address to get rid of bits on left
    unsigned int shiftedAddress = maskedAddr >> shift; // We shift out the bits on the right to get rid of them and have our page number
    return shiftedAddress;
}