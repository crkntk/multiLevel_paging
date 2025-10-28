// Name: Carlos Reyes REDID: 131068259
using namespace std;
#ifndef MAP_H
#define MAP_H
/*
This structure is to keep track of the map objects frames. Represents the a page table entry
for a mapping from virtual address to physical page number
We use the frame attribute to represent a valid or invalid frame. This is for the leaf nodes in our 
Page table tree structure array of mappings
*/
class Map
{
    public:
        Map(); //Constructor for Map object.It instantiates the frame to -1 for invalid and 1 for a valid frame
        int frame; //Frame number attribute that represents teh physical page number and is -1 for an invalid frame
};
#endif