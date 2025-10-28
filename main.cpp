#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <string>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <cmath>
#include <queue>
#include <map>
#include <set>
#include <tuple>
#include "page_table.h"
#include "vaddr_tracereader.h"
#include "log_helpers.h"
#define BITSYSTEM 32     // The bit addresses we are working with. Here we have a 32 bit unsigned integer
#define BITSTRINGBITS 16 // Number of bits available for bit string update for page replacment
using namespace std;
struct LoadedPage
{
    /*This structure is to keep track of the loaded pages and attributes for pagereplacement*/
    unsigned int VPN;       // Page's virtual page number
    int frameNum;           // Page physical frame number
    unsigned int bitString; // Bit string to keep track of aging in the current interval
    int lastAccessTime;     // Last time the page was accessed. Will change everytime the address is accessed
};

void updateBitStrings(map<unsigned int, LoadedPage *> &LoadedPagesMap, set<unsigned int> &LoadedIntervalPages, int bitStringLen)
{
    /*This function updates the loaded pages map bit string for each loaded page in the laoded pages map.
    The loaded pages interval is the set of the pages that were access during the bit string interval
    The bit string length is also inputed order to specify the amount of bits available for the bit string.
    We access our containers by refrence since we have to updates the bit string on the loaded pages
    */
    unsigned int mostSignificantBit = 1 << (bitStringLen - 1); // most significant bit for the length of our bit string
    for (auto &loadedPage : LoadedPagesMap)
    {
        // This loop iterates through oru mappings and updates the string.
        // If its not found in the interval set then we dont update the most significant bit to 1
        unsigned int currBitString = (loadedPage.second->bitString) >> 1; // shift our bit string
        if ((LoadedIntervalPages).find(loadedPage.first) != (LoadedIntervalPages).end())
        {
            // branch to check to see if its in our set and then we or it with the most significant bit to 1
            loadedPage.second->bitString = currBitString | mostSignificantBit;
        }
        else
        {
            // if we dont find in our set then we only update with the shifted value
            loadedPage.second->bitString = currBitString;
        }
    }
}

unsigned int getVictimPage(map<unsigned int, LoadedPage *> *LoadedPagesMap)
{
    /*This function looks for a page to replace when we neecd to have page replacement in our loading page simulation
    It takes a pointer to our map with key: Virtual Page number, value: loaded page pointer
    Our bitstring with the lowest number is evicted and if pages have the same number then they
    are evicted based on which one has the greater last access attribute which is the last time it was accessed in the simulation
    */
    auto pagesIterator = (*LoadedPagesMap).begin(); // Our maping container iterator
    LoadedPage *victimPage = pagesIterator->second; // We want the first page
    LoadedPage *currPage;                           // The current page to compare to
    for (const auto &pagePair : *LoadedPagesMap)
    {
        // This function iterates thhrough our loaded pages map to find a page to evict based on bit string and last accessed
        // Currently runs Theta(n) since it iterates through the whole list but with a better sorting algorithm and container redisign this should have a better runtime
        currPage = pagePair.second;
        if (pagePair.first == victimPage->VPN) // We want to skip the first page since we already have it
        {
            continue;
        }
        if (currPage->bitString < victimPage->bitString)
        {
            // Compare bit strings and change the vicitim page if a lower bit string is found
            victimPage = &(*currPage);
        }
        else if ((currPage->bitString == victimPage->bitString) && (currPage->lastAccessTime < victimPage->lastAccessTime))
        {
            // If we have bit strings equal then compare based on last accessed
            victimPage = &(*currPage);
        }
    }
    return victimPage->VPN;
}
int main(int argc, char **argv)
{
    /*This is the main entry of our program. It simulates demand paging for virtual memory mechanism with page replacemnt */
    // Set default values for arguments extracted
    bool processAll = true;       // Flag to process all addresses in trace file
    int numProcesses = 0;         // Number of addresses to Process
    int availableFrames = 999999; // Available frames for our page table
    int intervalNFU = 10;         // Interval to update our bitstrings on
    string logMode = "summary";   // string to tell what to log on our standard output
    int option;                   /* command line switch */
    while ((option = getopt(argc, argv, "n:f:b:l:")) != -1)
    {
        /* If the option has an argument, optarg is set to point to the
         * argument associated with the option.  For example, if
         * -n is processed, optarg points to "56" in the example above.
         */
        switch (option)
        {
        case 'n':
            // Number of addresses to process
            numProcesses = atoi(optarg);
            processAll = false; // We dont process all addresses
            break;
        case 'f':
            availableFrames = atoi(optarg); // Number of available frames
            break;
        case 'b':
            intervalNFU = atoi(optarg); // Interval extraction
            break;
        case 'l':
            logMode = optarg; // Get logging string
            break;
        default:
            break;
        }
    }
    if (!processAll && (numProcesses < 1))
    {
        // Error if number of addresses to process is less than 1
        cout << "Number of memory accesses must be a number and greater than 0" << endl;
        exit(1);
    }
    if (availableFrames < 1)
    {
        // Our page table available frames need to be greater than 1
        cout << "Number of available frames must be a number and greater than 0" << endl;
        exit(1);
    }
    if (intervalNFU < 1)
    {
        // Interval give must be greater than 1
        cout << "Bit string update interval must be a number and greater than 0" << endl;
        exit(1);
    }
    int idx = optind;
    vector<int> bitsPerLevel; // vector to store how many bits per level do we need
    // getting file name and instantiate string line and a stream to read each line frome the file
    string fileName = argv[idx]; // get file name
    int tableDepth = -1;         // Initialize table depth to one lower since we will add a level bit later. Table depth is root starting at 0
    int currBit;                 // The current bit being extracted
    int totalBits = 0;           // How many total bits do we have in our bit level extraction
    int levelNumber = 0;         // The level we are in for error output only
    for (int i = idx + 1; i < argc; ++i)
    {
        // This loop iterates through the bits per level input and extracts each bit for building our page table structure
        currBit = atoi(argv[i]);
        totalBits += currBit;
        if (currBit < 1)
        {
            // check to see that our bits are always valid number greater than 1
            cout << "Level " << levelNumber << " page table must be at least 1 bit" << endl;
            exit(1);
        }
        bitsPerLevel.push_back(currBit); // store our bit
        tableDepth += 1;                 // add to our table depth. It is by index
        levelNumber += 1;                // What level we are in for error output loggin purposes
    }
    if (totalBits > 28)
    {
        // We check that the total number of bits given is less than 28
        cout << "Too many bits used in page tables" << endl;
        exit(1);
    }
    PageTable *mainTable = new PageTable(bitsPerLevel, BITSYSTEM, tableDepth); // We build our table pointer uisng the bit system 32 and the table depth
    // Logging for bitmask
    if (logMode == "bitmasks")
    {
        // Branch for logging the masks at each level of our page table
        unsigned int masksArray[mainTable->tableDepth + 1]; // We need a pointer for our logging function so we build an array
        for (int i = 0; i <= (mainTable->tableDepth); i++)
        {
            // build array pointer for logging our masks for each level of our page table
            masksArray[i] = mainTable->BitMaskArr.at(i);
        }
        log_bitmasks(mainTable->tableDepth + 1, masksArray); // log our bit masks and exit
        return 0;
    }
    // file Parsing
    p2AddrTr mtrace;                         // trace object for extracting addresses
    FILE *ptrFile;                           // file pointer for function to extract addresses
    unsigned int vAddr;                      // our unsigned integer variable for addresses
    int addressCount = 0;                    // Amount of addresses we have processes
    ptrFile = fopen(fileName.c_str(), "rb"); // open file with rb sinc we are reading bytes
    if (ptrFile == NULL)
    {
        // check if file is valid and was opened
        cout << "Unable to open <<" << fileName.c_str() << ">>" << endl;
        exit(1);
    }
    map<unsigned int, LoadedPage *> LoadedPagesMap; // Map to store our pages that have been loaded with information for updating and page replacement. Key:VPN, Value: Loaded page pointer
    set<unsigned int> LoadedIntervalPages;          // Set of pages loaded in given interval for page replacement
    int numPageHits = 0;                            // Variable for how many hits we have when we search for an address
    int numPageRepl = 0;                            // How many page replacement have happend
    int numFramesAllocated = 0;                     // How many frames have we allocated in our page table
    while (NextAddress(ptrFile, &mtrace) && (processAll || addressCount < numProcesses))
    {
        // This loop calls next addres function that reads an addres from the ptrFile and stores it in mtrace
        // We check if we need to process all or only a certain number of number of addresses processed that means that our addres count has to be
        // lower than the number of addresses to process
        addressCount += 1;                                                                                            // add to our total address processed
        bool pageReplacement = false;                                                                                 // Tells us if a page replacement need to happen
        bool pageHit = false;                                                                                         // If there was a hit searching the page table
        bool intervalUpdate = (addressCount % intervalNFU) == 0;                                                      // This is to flag if we need to do a bit string update which means current interval has ended
        Map *victimMap = nullptr;                                                                                     // The victim map for page replacement
        unsigned int victimPageVPN = -1;                                                                              // Set defailt value for a page replacement vpn
        unsigned int vicitmPageBitstring = 0;                                                                         // set default value for page replacemnt
        vAddr = mtrace.addr;                                                                                          // Get the current address
        unsigned int VPN = mainTable->extractVPNFromVirtualAddress(vAddr, mainTable->fullVpnMask, mainTable->offset); // Extract the virtual page number using the offset and vpn mask
        unsigned int translatedAdd;                                                                                   // Variable for translated address to phsyical
        unsigned int offsetHex = mainTable->extractOffsetFromVirtualAddress(vAddr);                                   // Offset for virtual Address
        LoadedIntervalPages.insert(VPN);                                                                              // We first insert into our loaded pages set to avoid any conflicts with page replacement
        if (intervalUpdate)
        {
            // Branch to update our bitstrings for the current interval. Bitstringbits is the number of bits availbable for our bitstring
            updateBitStrings(LoadedPagesMap, LoadedIntervalPages, BITSTRINGBITS);
            LoadedIntervalPages.clear(); // clear our set for next interval
        }
        Map *targetMap = mainTable->searchMappedPfn(vAddr); // Search our page table for the virtual address
        if (targetMap != nullptr)
        {
            // If we return a map object in our search on our page table then it was found
            pageHit = true;                                                                                              // set address hit flage to ture
            numPageHits += 1;                                                                                            // increase number of hits
            LoadedPagesMap[VPN]->lastAccessTime = addressCount;                                                          // Updated our last access time in our loaded pages map to amount of addresses processed so far
            translatedAdd = (targetMap->frame << mainTable->offset) | mainTable->extractOffsetFromVirtualAddress(vAddr); // We use our page table frame with our virtual address offset to get our physical translated address
        }
        else
        {
            // branch if our return after search was null pointer then it means address was not found and needs to be inserted
            pageHit = false;   // set hit search flag to false
            int insertedFrame; // the frame number inserted. This could be a page replacement
            if (mainTable->currFrameNum < availableFrames)
            {
                // Bring if we are still withing the range of our availble frames for our page table
                numFramesAllocated += 1;                                        // Increase our frames allocated
                mainTable->insertMapForVpn2Pfn(vAddr, mainTable->currFrameNum); // Insert teh virtual address with the frame
                insertedFrame = mainTable->currFrameNum;                        // set inserted frame number to the frame inserted
                mainTable->currFrameNum += 1;                                   // Change the tables current frame for later insertions
            }
            else
            {
                // If our available frames are not within the range then we need to trigger a page replacement
                numPageRepl += 1;                                                             // Increase the number of page replacements
                victimPageVPN = getVictimPage(&LoadedPagesMap);                               // Find a page to replace vpn in our pagetable using the laoded pages and bitstrings and last access times
                LoadedPage *victimPage = LoadedPagesMap[victimPageVPN];                       // get the victim page from our loaded pages map
                vicitmPageBitstring = victimPage->bitString;                                  // Get the victim page bit string for logging
                victimMap = mainTable->searchMappedPfn(victimPage->VPN << mainTable->offset); // Search page table for vicitme frame map structure to get the frame number to replace
                mainTable->insertMapForVpn2Pfn(vAddr, victimPage->frameNum);                  // Insert new page with the victim frames number
                insertedFrame = victimPage->frameNum;                                         // save the inserted replaced frame number
                victimMap->frame = -1;                                                        // Invalidate the victime frames map structure in page table. -1 means its invalid
                LoadedPagesMap.erase(victimPageVPN);                                          // erase the vpn from our loaded pages mapp
            }
            // Created a loadded page object for hte new address that was inserted
            LoadedPagesMap[VPN] = new LoadedPage{
                VPN,                      // virtual page number
                insertedFrame,            // frame that was inserted
                1 << (BITSTRINGBITS - 1), // default value for our bit string
                addressCount              // for last access is the current address count
            };
            translatedAdd = (insertedFrame << mainTable->offset) | mainTable->extractOffsetFromVirtualAddress(vAddr); // Translation of our inserted address using fram number and the extracted offset
        }
        // Logging for our virtual addresses output input arguments
        if (logMode == "va2pa")
        {
            //logs our translated phsyical address
            log_va2pa(vAddr, translatedAdd);
        }
        else if (logMode == "vpns_pfn")
        {
            //logs the virtual page number for each level alogn with the frame
            unsigned int levelVpnArr[mainTable->tableDepth + 1];//create and array of size of the table. Plus one since we are 0 indexed
            for (int i = 0; i <= mainTable->tableDepth; ++i)
            {
                //Extract page number for eadch level by usint the levels mask and shift to extract it
                //store in array for log function
                unsigned int mask = mainTable->BitMaskArr.at(i);
                int shift = mainTable->ShiftArr.at(i);
                unsigned int levelVpn = mainTable->root->extractVPNFromVirtualAddress(vAddr, mask, shift);
                levelVpnArr[i] = levelVpn;
            }
            //log function to output the page numbers at each level and frame number using the translated address
            //The translated address only has to be shifted to the right by the offset to get the frame number
            log_vpns_pfn(mainTable->tableDepth + 1, levelVpnArr, translatedAdd >> mainTable->offset);
        }
        else if (logMode == "vpn2pfn_pr")
        {
            //Log the vpn, pfn, replaced victim’s vpn and bitstring if page replacement along with its hits flag for current address
            log_mapping(VPN, translatedAdd >> mainTable->offset, victimPageVPN, vicitmPageBitstring, pageHit);
        }
        else if (logMode == "offset")
        {
            //Log the offset of the current virtual address. We extract the offset from the virtual address
            print_num_inHex(mainTable->extractOffsetFromVirtualAddress(vAddr)); //Pass to function to to log as hex number
        }
    }
    if (logMode == "summary")
    {
        /*Log summary statistics
            include the page size, number of addresses processed, hit
            and miss rates for pagetable walk, number of page replacements,
            number of frames allocated, total number of page table entries
        */
        int numEntries = mainTable->countTableEntries(mainTable->root); //Extract the number of entries in the page table we crated
        //we pass the page size by using the number of offset bits power to the two. This shows the page size
        log_summary(pow(2, mainTable->offset), numPageRepl, numPageHits, addressCount, numFramesAllocated, numEntries);
    }
    return 0;
}