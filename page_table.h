// Name: Carlos Reyes REDID: 131068259
#include <vector>
#include "page_node.h"
#include "map.h"
using namespace std;
#ifndef PAGETABLE_H
#define PAGETABLE_H
/* 
This structure is our page table structure for our multilevel page table
It stores all attributes needed to build page table and inset and find virtual address
It store a pointer to the root node that is the first level of our tree page table
*/
class PageTable
{
public:
    PageTable(vector<int> bitsPerLevel, int bitSystem, int tableDepth); //Constructor for page table bitsperlevel is the bits per each level of the tree. Bit system is the bits we have available for the virtual address
    int currFrameNum;   //Current frame number for the tree to assign frames and keep track of available frames
    int tableDepth;     //Depth of table indexed at 0 for the root node
    int offset;     //The amount of bits allocated for the offset
    int bitSystem;  //The type of system we are working with means the available bits for the virtual address simulation
    unsigned int fullVpnMask;   //Full mask to mask our vpn and extract offset
    vector<int> BitMaskArr; //Vector to store the number of bits for each level of our tree
    vector<int> ShiftArr; //Vector to store the shift needed to extract the page number at this level
    vector<int> entryCount; //How many entries are allowed in this level to store the children pointers
    PageNode *root; //Pointer to our root node
    Map *searchMappedPfn(unsigned int virtualAddress); //Search for a virtual address full vpn in our page table tree. Returns a map object with frame number and validity info
    void insertMapForVpn2Pfn(unsigned int virtualAddress, int frame); //Insert a virtual address into our page table using the frame number for the map
    unsigned int extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift); //Extract the full virtual page number 
    unsigned int extractOffsetFromVirtualAddress(unsigned int virtualAddress); //Extract the offset from the virtual address
    int countTableEntries(PageNode *parent);//Count the number of page table entries in our multilevel page table tree structure. Takes a page node which is the root

private:
    void createTableArrays(vector<int> bitsPerLevel);//Function to create the dynamic arrays Bitmask, ShiftArr, entryCOunt
};
#endif
