#include <cmath>
#include "page_table.h"
#include <vector>
using namespace std;
PageTable::PageTable(vector<int> bitsPerLevel, int bitSystem, int tableDepth)
{
    /*This constructor creates the page table intitally with given bits containers to track the sizes of each level and 
    creates the vectors from the bits input vector and table depth
    */
    this->tableDepth = tableDepth; //Table depth
    this->currFrameNum = 0; //current frame for first map object
    int totalLevelCount = 0; //How many bits in total allowed. Need for offset calculation
    this->bitSystem = bitSystem; //The bit system or bits available for virtuall address
    for (int i = 0; i < bitsPerLevel.size(); i++)
    {
        //This loop get the bit per level to calculate the entry level amount of entries
        int currBit = bitsPerLevel.at(i); //get current bit from vector
        this->entryCount.push_back(pow(2, currBit)); // Get teh entry count by get 2^current bit and store in our per level entry count
        totalLevelCount += currBit; //Add the current bit to our total amount of bits for all levels
    }
    this->offset = bitSystem - totalLevelCount; //Calculate the offset bits by getting the total bits for the virtual address minus the bits for each level
    this->createTableArrays(bitsPerLevel); //crate the table arrays to track the counts, bits per level, and masks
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
        int currBit = bitsPerLevel.at(i); //Get the bit for that level
        // add the entry level counts
        aMask = 1; //initall mask
        unsigned int numOfMaskBits = currBit; //How many bits we need to mask
        /* after the following loop, aMask will become 0xF */
        for (int b = 1; b < numOfMaskBits; b++)
        {
            //Again we loop to create our mask for the length of the bits we want to mask by using shift and or
            aMask = aMask << 1;
            aMask = aMask | 1;
        }
        // Shift into appropriate position
        int leftShift = totalProcessedBits; //How many position do we have to 
        aMask = aMask << leftShift; // aMask will become 0xF0
        this->ShiftArr.at(i) = totalProcessedBits;
        this->BitMaskArr.at(i) = aMask;
        totalProcessedBits += currBit;
    }
    return;
}

Map *PageTable::searchMappedPfn(unsigned int virtualAddress)
{
    return this->root->searchMappedPfn(virtualAddress);
}
void PageTable::insertMapForVpn2Pfn(unsigned int virtualAddress, int frame)
{
    this->root->insertMapForVpn2Pfn(virtualAddress, frame);
    return;
}
unsigned int PageTable::extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift)
{
    unsigned int shiftedAddress = virtualAddress >> shift;
    return shiftedAddress;
}
unsigned int PageTable::extractOffsetFromVirtualAddress(unsigned int virtualAddress)
{
    unsigned int fullMask = 0;
    for (unsigned int mask : this->BitMaskArr)
    {
        fullMask += mask;
    }
    return (~fullMask) & virtualAddress;
}

int PageTable::countTableEntries(PageNode *parent)
{
    if (parent->leafMapArr != nullptr)
    {
        int leafLevelSize = this->entryCount.at(this->tableDepth);
        return leafLevelSize;
    }
    int nodeChildrenSize = this->entryCount.at(parent->depth);
    int count = nodeChildrenSize;
    for (int i = 0; i < nodeChildrenSize; i++)
    {
        if (parent->nextLevel[i] != nullptr)
        {
            count = count + countTableEntries(parent->nextLevel[i]);
        }
    }
    return count;
}