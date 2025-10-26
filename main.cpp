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

using namespace std;
struct LoadedPage
{
    unsigned int VPN;
    int frameNum;
    unsigned int bitString;
    int lastAccessTime;
};
struct LoadedPageComparator
{
    bool operator()(const LoadedPage *higherPage, const LoadedPage *lowerPage) const
    {
        // This i sour comparator in order ot have stable sort in our IO/Blocked queueu
        if (higherPage->bitString != lowerPage->bitString)
        {
            // this is normal comparison for ascending order if the value we are comparing is bigger
            return higherPage->bitString > lowerPage->bitString;
        }
        // In this case the bursts are equal so we want to give priority to the process that was sent first
        // by using its blcoked priority we set right before its intiation of IO time
        return higherPage->lastAccessTime < lowerPage->lastAccessTime;
    }
};

void updateBitStrings(map<unsigned int, LoadedPage *> &LoadedPagesMap, set<unsigned int> &LoadedIntervalPages, int bitStringLen)
{
    unsigned int mostSignificantBit = 1 << (bitStringLen - 1);
    for (auto &loadedPage : LoadedPagesMap)
    {
        unsigned int currBitString = (loadedPage.second->bitString) >> 1;
        if ((LoadedIntervalPages).find(loadedPage.first) != (LoadedIntervalPages).end())
        {
            loadedPage.second->bitString = currBitString | mostSignificantBit;
        }
        else
        {
            loadedPage.second->bitString = currBitString;
        }
    }
}

unsigned int getVictimPage(map<unsigned int, LoadedPage *> *LoadedPagesMap)
{
    auto pagesIterator = (*LoadedPagesMap).begin();
    LoadedPage *victimPage = pagesIterator->second;
    LoadedPage *currPage;
    for (const auto &pagePair : *LoadedPagesMap)
    {
        currPage = pagePair.second;
        if (pagePair.first == victimPage->VPN)
        {
            continue;
        }
        if (currPage->bitString < victimPage->bitString)
        {
            victimPage = &(*currPage);
        }
        else if ((currPage->bitString == victimPage->bitString) && (currPage->lastAccessTime < victimPage->lastAccessTime))
        {
            victimPage = &(*currPage);
        }
    }
    return victimPage->VPN;
}
int main(int argc, char **argv)
{
    bool processAll = true;
    int numProcesses = 0;
    int availableFrames = 999999;
    int intervalNFU = 10;
    string logMode = "summary";
    int option; /* command line switch */
    while ((option = getopt(argc, argv, "n:f:b:l:")) != -1)
    {
        /* If the option has an argument, optarg is set to point to the
         * argument associated with the option.  For example, if
         * -n is processed, optarg points to "56" in the example above.
         */
        switch (option)
        {
        case 'n':

            numProcesses = atoi(optarg);
            processAll = false;
            break;
        case 'f':
            availableFrames = atoi(optarg);
            break;
        case 'b':
            intervalNFU = atoi(optarg);
            break;
        case 'l':
            logMode = optarg;
            break;
        default:
            break;
        }
    }
    if (!processAll && (numProcesses < 1))
    {
        cout << "Number of memory accesses must be a number and greater than 0" << endl;
        exit(1);
    }
    if (availableFrames < 1)
    {
        cout << "Number of available frames must be a number and greater than 0" << endl;
        exit(1);
    }
    if (intervalNFU < 1)
    {
        cout << "Bit string update interval must be a number and greater than 0" << endl;
        exit(1);
    }
    int idx = optind;
    vector<int> bitsPerLevel;
    // getting file name and instantiate string line and a stream to read each line frome the file
    string fileName = argv[idx];
    int tableDepth = -1;
    int currBit;
    int totalBits = 0;
    int levelNumber = 0;
    for (int i = idx + 1; i < argc; ++i)
    {
        currBit = atoi(argv[i]);
        totalBits += currBit;
        if (currBit < 1)
        {
            cout << "Level " << levelNumber << " page table must be at least 1 bit" << endl;
            exit(1);
        }
        bitsPerLevel.push_back(currBit);
        tableDepth += 1;
        levelNumber += 1;
    }
    if (totalBits > 28)
    {
        cout << "Too many bits used in page tables" << endl;
        exit(1);
    }
    PageTable *mainTable = new PageTable(bitsPerLevel, 32, tableDepth);
    // Logging for bitmask
    if (logMode == "bitmasks")
    {

        unsigned int masksArray[mainTable->tableDepth + 1];
        for (int i = 0; i <= (mainTable->tableDepth); i++)
        {
            masksArray[i] = mainTable->BitMaskArr.at(i);
        }
        log_bitmasks(mainTable->tableDepth + 1, masksArray);
        return 0;
    }
    // file Parsing
    p2AddrTr mtrace;
    FILE *ptrFile;
    unsigned int vAddr;
    int addressCount = 0;
    ptrFile = fopen(fileName.c_str(), "rb");
    if (ptrFile == NULL)
    {
        cout << "Unable to open <<" << fileName.c_str() << ">>" << endl;
        exit(1);
    }
    // no comparator needed will just need to iterate throught the whole list and compare
    // bit strings and last accessed times
    map<unsigned int, LoadedPage *> LoadedPagesMap;
    set<unsigned int> LoadedIntervalPages;
    int numPageHits = 0;
    int numPageRepl = 0;
    int numFramesAllocated = 0;
    // remember to use pointers for both containers this way you dont have to check if it exists
    // since if the search returns null then it will trigger an insert and thats how we know
    // if its in the set or not you dont have to actually check
    while (NextAddress(ptrFile, &mtrace) && (processAll || addressCount < numProcesses))
    {
        addressCount += 1;
        bool pageReplacement = false;
        bool pageHit = false;
        bool intervalUpdate = (addressCount % intervalNFU) == 0;
        Map *victimMap = nullptr;
        unsigned int victimPageVPN = -1;
        unsigned int vicitmPageBitstring = 0;
        vAddr = mtrace.addr;
        unsigned int VPN = mainTable->extractVPNFromVirtualAddress(vAddr, mainTable->fullVpnMask, mainTable->offset);
        unsigned int translatedAdd;
        unsigned int offsetHex = mainTable->extractOffsetFromVirtualAddress(vAddr);
        LoadedIntervalPages.insert(VPN);
        if (intervalUpdate)
        {
            updateBitStrings(LoadedPagesMap, LoadedIntervalPages, 16);
            LoadedIntervalPages.clear();
        }
        Map *targetMap = mainTable->searchMappedPfn(vAddr);
        if (targetMap != nullptr)
        {
            // cout << "PageHit" << endl;
            pageHit = true;
            numPageHits += 1;
            LoadedPagesMap[VPN]->lastAccessTime = addressCount;
            translatedAdd = (targetMap->frame << mainTable->offset) | mainTable->extractOffsetFromVirtualAddress(vAddr);
        }
        else
        {
            // cout << "PageMiss" << endl;
            pageHit = false;
            int insertedFrame;
            if (mainTable->currFrameNum < availableFrames)
            {
                numFramesAllocated += 1;
                mainTable->insertMapForVpn2Pfn(vAddr, mainTable->currFrameNum);
                insertedFrame = mainTable->currFrameNum;
                mainTable->currFrameNum += 1;
            }
            else
            { // trigger a replacement
                numPageRepl += 1;
                victimPageVPN = getVictimPage(&LoadedPagesMap);
                LoadedPage *victimPage = LoadedPagesMap[victimPageVPN];
                vicitmPageBitstring = victimPage->bitString;
                victimMap = mainTable->searchMappedPfn(victimPage->VPN << mainTable->offset);
                mainTable->insertMapForVpn2Pfn(vAddr, victimPage->frameNum);
                insertedFrame = victimPage->frameNum;
                victimMap->frame = -1;
                LoadedPagesMap.erase(victimPageVPN);
            }
            LoadedPagesMap[VPN] = new LoadedPage{
                VPN,
                insertedFrame,
                1 << 15,
                addressCount};
            translatedAdd = (insertedFrame << mainTable->offset) | mainTable->extractOffsetFromVirtualAddress(vAddr);
        }
        // logging
        if (logMode == "va2pa")
        {
            log_va2pa(vAddr, translatedAdd);
        }
        else if (logMode == "vpns_pfn")
        {
            unsigned int levelVpnArr[mainTable->tableDepth + 1];
            for (int i = 0; i <= mainTable->tableDepth; ++i)
            {
                unsigned int mask = mainTable->BitMaskArr.at(i);
                int shift = mainTable->ShiftArr.at(i);
                unsigned int levelVpn = mainTable->root->extractVPNFromVirtualAddress(vAddr, mask, shift);
                levelVpnArr[i] = levelVpn;
            }
            log_vpns_pfn(mainTable->tableDepth + 1, levelVpnArr, translatedAdd >> mainTable->offset);
        }
        else if (logMode == "vpn2pfn_pr")
        {
            log_mapping(VPN, translatedAdd >> mainTable->offset, victimPageVPN, vicitmPageBitstring, pageHit);
        }
        else if (logMode == "offset")
        {
            print_num_inHex(mainTable->extractOffsetFromVirtualAddress(vAddr));
        }
    }
    if (logMode == "summary")
    {
        int numEntries = mainTable->countTableEntries(mainTable->root);
        log_summary(pow(2, mainTable->offset), numPageRepl, numPageHits, addressCount, numFramesAllocated, numEntries);
    }
    return 0;
}