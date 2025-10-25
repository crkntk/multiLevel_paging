#include <cmath>
#include "page_table.h"
#include <vector>
using namespace std;
PageTable::PageTable(vector<int> bitsPerLevel, int bitSystem, int tableDepth)
{
    this->tableDepth = tableDepth;
    this->currFrameNum = 0;
    int totalLevelCount = 0;
    this->bitSystem = bitSystem;
    for (int i = 0; i < bitsPerLevel.size(); i++)
    {
        int currBit = bitsPerLevel.at(i);
        this->entryCount.push_back(pow(2, currBit));
        totalLevelCount += currBit;
    }
    this->offset = bitSystem - totalLevelCount;
    this->createTableArrays(bitsPerLevel);
    this->root = new PageNode(this, 0, this->entryCount.at(0));
    // need to create masks
}

void PageTable::createTableArrays(vector<int> bitsPerLevel)
{
    int totalProcessedBits = this->offset;
    unsigned int aMask = 1;
    for (int b = 1; b < totalProcessedBits; b++)
    {
        aMask = aMask << 1;
        aMask = aMask | 1;
    }
    this->fullVpnMask = aMask;
    for (int i = bitsPerLevel.size() - 1; i >= 0; i--)
    {
        int currBit = bitsPerLevel.at(i);
        // add the entry level counts
        this->entryCount.insert((this->entryCount).begin() + i, pow(2, currBit));
        aMask = 1;
        unsigned int numOfMaskBits = currBit;
        /* after the following loop, aMask will become 0xF */
        for (int b = 1; b < numOfMaskBits; b++)
        {
            aMask = aMask << 1;
            aMask = aMask | 1;
        }
        // Shift into appropriate position, for this example, shift to left by 4 bits
        int leftShift = totalProcessedBits;
        aMask = aMask << leftShift; // aMask will become 0xF0
        this->ShiftArr.insert((this->ShiftArr).begin() + i, totalProcessedBits);
        this->BitMaskArr.insert((this->BitMaskArr).begin() + i, aMask);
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
    this->root->insertMapForVpn2Pfn(virtualAddress, this->currFrameNum);
    return;
}
unsigned int PageTable::extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift)
{
    unsigned int maskedAddr = virtualAddress & mask;
    unsigned int shiftedAddress = maskedAddr >> shift;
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

int PageTable::countTableEntries(PageNode *parent){
    int count = 0;
    if(parent->leafMapArr != nullptr){
        int leafLevelSize = this->entryCount.at(this->tableDepth-1);
        for(int i = 0; i < leafLevelSize;i++){
            if(parent->leafMapArr[i]!=nullptr){
                count +=1;
            }
        }
        return count;
    }
    int nodeChildrenSize = this->entryCount.at(parent->depth);
    
    for(int i=0; i<nodeChildrenSize; i++){
        if(parent->nextLevel[i] != nullptr){
            count = count + countTableEntries(parent->nextLevel[i]) + 1;
        }
    }
    return count;
}