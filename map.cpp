// Name: Carlos Reyes REDID: 131068259
#include "map.h"

Map::Map(){
    /*
    This is a constructor for a map object for the leaf node array in our page table
    We instantiate our frame number to -1 to represent an invalid frame
    */
    this->frame = -1;
}