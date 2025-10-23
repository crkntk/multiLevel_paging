#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <string>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <cmath>
#include "page_table.h"
#include "vaddr_tracereader.h"

using namespace std;
struct LoadedPage
{
    unsigned int VPN;
    int frameNum;
    unsigned int bitString;
    int lastAccessTime;
};
int main(int argc, char **argv)
{
    bool processAll = true;
    int numProcesses;
    int availableFrames = 999999;
    int intervalNFU = 10;
    string logMode = "summary";
    int option; /* command line switch */
    while ((option = getopt(argc, argv, "n:f:b:l")) != -1)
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

            int idx = optind;
            vector<int> bitsPerLevel;
            // getting file name and instantiate string line and a stream to read each line frome the file
            string fileName = argv[idx];
            int tableDepth = -1;
            for (int i = idx + 1; i <= argc - 1; i++)
            {
                bitsPerLevel.push_back(atoi(argv[i]));
                tableDepth += 1;
            }
            PageTable *mainTable = new PageTable(bitsPerLevel, 32, tableDepth);
            // file Parsing
            string fileName = argv[idx];
            p2AddrTr mtrace;
            FILE *ptrFile;
            unsigned int vAddr;
            int addressCOunt = 0;
            ptrFile = fopen(fileName.c_str(), "w");
            while (NextAddress(ptrFile, &mtrace))
            {
                vAddr = mtrace.addr;
                Map *targetMap = mainTable->searchMappedPfn(vAddr);
                if (targetMap != nullptr)
                {
                }
                else
                {
                    if (mainTable->currFrameNum < availableFrames)
                    {
                    }
                    else
                    {
                    }
                }
            }
        }
    }

    return 0;
}