// Name: Carlos Reyes REDID: 131068259
#include <cmath>
#include "page_table.h"
#include <vector>
using namespace std;
PageTable::PageTable(vector<int> bitsPerLevel, int bitSystem, int tableDepth)
{
    /*
    This constructor creates the page table initially with given bits containers to track the sizes of each level and 
    creates the vectors from the bits input vector and table depth
    */
    this->tableDepth = tableDepth; //Table depth
    this->currFrameNum = 0; //current frame for first map object
    int totalLevelCount = 0; //How many bits in total allowed. Need for offset calculation
    this->bitSystem = bitSystem; //The bit system or bits available for virtual address
    for (unsigned int i = 0; i < bitsPerLevel.size(); i++)
    {
        //This loop get the bit per level to calculate the entry level amount of entries
        int currBit = bitsPerLevel.at(i); //get current bit from vector
        this->entryCount.push_back(pow(2, currBit)); // Get teh entry count by get 2^current bit and store in our per level entry count
        totalLevelCount += currBit; //Add the current bit to our total amount of bits for all levels
    }
    this->offset = bitSystem - totalLevelCount; //Calculate the offset bits by getting the total bits for the virtual address minus the bits for each level
    this->createTableArrays(bitsPerLevel); //Call function to create the table arrays to track the counts, bits per level, and masks
    this->root = new PageNode(this, 0, this->entryCount.at(0)); //Create root page node with the pointer back to the table, level of the node and how many entries that node should have which is in entry count
}

void PageTable::createTableArrays(vector<int> bitsPerLevel)
{
    /*
    This function creates page table arrays using the dynamic array bits perl level that
    has the amount of bits allowed for that current level
    */
    this->ShiftArr.resize(bitsPerLevel.size()); //Allocate size for the shifts array per level
    this->BitMaskArr.resize(bitsPerLevel.size()); //Allocate size for the masks array per level
    int totalProcessedBits = this->offset; // We start off by making the full vpn mask to get offset later
    unsigned int aMask = 1;//create initial mask bit with 1
    for (int b = 1; b <= totalProcessedBits; b++)
    {
        //This loop creates the mask by shifting 1 and bit wise or to add a 1 at the start
        //We do it for hte offset amount to get the full vpn mask
        aMask = aMask << 1;
        aMask = aMask | 1;
    }
    this->fullVpnMask = aMask; //store vpn mask
    for (int i = bitsPerLevel.size() - 1; i >= 0; i--)
    {
        //This loop goes through each level and creates a mask for each level to extract the page number for that level
        //We start at the end because its easier to build backwards when we already have the offset bits
        int currBit = bitsPerLevel.at(i); //Get the bit for that level
        // add the entry level counts
        aMask = 1; //initall mask
        unsigned int numOfMaskBits = currBit; //How many bits we need to mask
        /* after the following loop, aMask will become 0xF */
        for (unsigned int b = 1; b < numOfMaskBits; b++)
        {
            //Again we loop to create our mask for the length of the bits we want to mask by using shift and or
            aMask = aMask << 1;
            aMask = aMask | 1;
        }
        //Shift into appropriate position for our mask
        int leftShift = totalProcessedBits; //How many position do we have to shift by is our total process bits
        aMask = aMask << leftShift; // aShift our mask to the left by the right amount of total bits
        this->ShiftArr.at(i) = totalProcessedBits; //We add to the shifts vector by our total process bits which we shifted to the left by
        this->BitMaskArr.at(i) = aMask; //We add our mask to our masks per level vector
        totalProcessedBits += currBit; //Add to our total processed bits the current bit for the next level calculation
    }
    return;
}

Map *PageTable::searchMappedPfn(unsigned int virtualAddress)
{
    /* 
    This function searches the pagenode tree for the virtual address full vpn by level
    It delegates the function to search per level to the root page node
    The root node is our starting node for page node
    */
    return this->root->searchMappedPfn(virtualAddress);
}
void PageTable::insertMapForVpn2Pfn(unsigned int virtualAddress, int frame)
{
    /*
    This function inserts a virtual address to our page table with a given frame number
    This delegates the insert to the root node since thats the first page node in our tree pageTable
    */
    this->root->insertMapForVpn2Pfn(virtualAddress, frame);
    return;
}
unsigned int PageTable::extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift)
{
    /*
    This function extracts the the full virtual page number by shifting 
    to the rightby the offset
    */
    unsigned int shiftedAddress = virtualAddress >> shift;
    return shiftedAddress;
}
unsigned int PageTable::extractOffsetFromVirtualAddress(unsigned int virtualAddress)
{
    /*This function extracts the offset by masking the full virtual page number*/
    unsigned int fullMask = 0; //Our initial mask
    for (unsigned int mask : this->BitMaskArr)
    {
        //This loop iterates through all our masks ber level of our tree to add them into a full mask for the whole virtual page number
        fullMask += mask;
    }
    return (~fullMask) & virtualAddress; //We bitwise not the full vpn mask in order to get the offset mask then we bitwise and with our virtual address to get the offset
}

int PageTable::countTableEntries(PageNode *parent)
{
    /*
    This function counts the number of entries in our page table starting from our root node
    This takes in a node which is the parent and checks the allocated nodes recursively as well for
    the entries that were allocated
    */
    if (parent->leafMapArr != nullptr)
    { 
        //Branch for a leaf node. In this case the mapp object array will not be nullptr
        int leafLevelSize = this->entryCount.at(this->tableDepth); //Get entries allocated for theleaf node from vector
        return leafLevelSize;
    }
    //If its a page node at a level not a leaf we need to recurse through all its allocated children 
    //and those that are not null as well
    int nodeChildrenSize = this->entryCount.at(parent->depth);//get size of the allocated children array
    int count = nodeChildrenSize; //How many children were allocated for this node
    for (int i = 0; i < nodeChildrenSize; i++)
    {
        //This loop iterates through all the children to see which ones have an inserted childe to recurse through it to count its allocated entries
        if (parent->nextLevel[i] != nullptr)
        {
            //If not pointer need to call function on that node
            count = count + countTableEntries(parent->nextLevel[i]);//add our current node number of entries to the call on each child
        }
    }
    //Once we have recursed we return the total amount of entries
    return count;
}