// Name: Carlos Reyes REDID: 131068259
#include "map.h"
using namespace std;
class PageTable; //Forward declaration to avoid cycle contradiction when compiling with Page Node
#ifndef PAGENODE_H
#define PAGENODE_H
/*
This data structure is a page node structure for our page table tree
It tracks the current depth of the node
It also tracks its children using a double pointer to next level
If its a leafnode the double pointer leaf map array holds all the pointer to the map objects for that leaf node
*/
class PageNode
{
public:
    PageNode(PageTable *pageTablePtr, int depth, int levelSize);    //Constructor for node using the depth of the node and level size for the amount of entries allocated for the children
    PageTable *PageTablePtr;    //Pointer back to our page table to access the per level attributes needed
    Map **leafMapArr;   //Double pointer only use for leaf node its an array of pointers to map objects for map frame validity
    int depth;  //Current depth in tree of this node
    PageNode **nextLevel;   //Double pointer for non leaf nodes that is an array of entries that are pointers to allocated page numbers for that level
    Map *searchMappedPfn(unsigned int virtualAddress);     //function to search the current node for the page number of the virtual address at that level of the current page node
    void insertMapForVpn2Pfn(unsigned int virtualAddress, int frame);   //Function to insert a address in our tree the vpn of the virtual address at that level will be inserted up to the leaf node then it store the frame number in our map object
    static unsigned int extractVPNFromVirtualAddress(unsigned int virtualAddress, unsigned int mask, unsigned int shift);   //This functions is used to extract the virtual page number for that level using mask and shift acting on the virtual address inputted
};
#endif