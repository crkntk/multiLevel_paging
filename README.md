DEMAND PAGING SIMULATOR (MULTI-LEVEL PAGE TABLE + PAGE REPLACEMENT)

  A C++11 simulator of demand paging in a 32-bit virtual address space using an N-level page table tree and a modified NFU (Not Frequently Used) with aging page-replacement policy. It reads a binary trace of virtual addresses, performs page-table walks, allocates frames on page faults, and (optionally) evicts pages when physical memory is full.

WHAT THIS SIMULATES

      For each virtual address in the trace:
      
      Split the virtual address into:
      
      VPN parts (one per page-table level, configured via CLI),
      
      plus the page offset (remaining bits).
      
      Walk the page table tree (root → … → leaf) to locate a VPN → PFN mapping.
      
      If the mapping exists → page hit → translate VA → PA.
      
      If the mapping does not exist → page fault:
      
      if a free frame exists → allocate the next PFN sequentially,
      
      else → run NFU-with-aging to pick a victim page, evict it, and reuse its PFN.
      
      Update per-page access history and (every “-b” accesses) update the aging bitstrings.

KEY FEATURES

    Configurable N-level paging (choose bits per level at runtime)
    
    Tree-based page table (internal nodes point to next-level nodes; leaf nodes store Map entries)
    
    Demand paging with sequential PFN allocation
    
    Page replacement (optional):
    
    Modified NFU with aging using a 16-bit aging counter
    
    Victim selection: smallest bitstring, tie-break by oldest last access time
    
    Multiple logging modes (bitmasks, VA→PA, VPNs→PFN, replacement logs, offset-only, summary)
    
    Summary stats: page size, hits/misses, frames allocated, page replacements, total page table entries

BUILD

      make
      
      This produces:
      
      ./pagingwithpr
      
      RUN
      
      Syntax:
      
      ./pagingwithpr [options] <trace_file> <level0_bits> <level1_bits> ... <levelN_bits>

Options:

      -n N Process only the first N memory accesses (default: process all)
      
      -f N Number of available physical frames (default: very large → effectively “infinite”)
      
      -b N Bitstring update interval for NFU aging (default: 10)
      
      -l mode Logging mode (default: summary)
      
      Logging modes (-l):
      
      bitmasks print masks for each level and exit
      
      va2pa print VA→PA translation per access
      
      vpns_pfn print per-level VPNs + PFN per access
      
      vpn2pfn_pr print VPN→PFN, page hit/miss, and replacement details (if any)
      
      offset print page offset per access
      
      summary print summary statistics (default)
      
      (Formats are emitted via log_helpers.* to match the assignment output requirements.)

EXAMPLES

      2-level page table (12 bits + 8 bits), summary output:
      
      ./pagingwithpr trace.tr 12 8
      
      3-level page table (6/8/8), show VPNs per level and PFN for first 1000 accesses:
      
      ./pagingwithpr -n 1000 -l vpns_pfn trace.tr 6 8 8
      
      Enable page replacement with 50 frames, update NFU aging every 20 accesses, and log replacements:
      
      ./pagingwithpr -n 3500 -f 50 -b 20 -l vpn2pfn_pr trace.tr 8 6 10

IMPLEMENTATION OVERVIEW

      Core data structures:
      
      PageTable
      
      Owns the level configuration (masks, shifts, entry counts), the page offset size, and the root node.
      
      PageNode
      
      Internal node: PageNode** nextLevel (sparse: only allocated along accessed paths)
      
      Leaf node: Map** leafMapArr (page table entries)
      
      Map
      
      Leaf entry storing frame (PFN). frame == -1 indicates invalid/unmapped.
      
      Page replacement (NFU + aging):
      
      The simulator maintains:
      
      a LoadedPagesMap keyed by full VPN → LoadedPage { VPN, frameNum, bitString, lastAccessTime }
      
      a LoadedIntervalPages set of VPNs referenced during the current interval
      
      On each interval boundary (-b):
      
      shift each page’s bitstring right by 1
      
      set MSB for pages referenced in the interval
      
      On eviction:
      
      choose smallest bitstring; tie-break by oldest access time
      
      invalidate evicted VPN mapping in the leaf Map (set frame = -1)
      
      remap the new VPN to the freed PFN

REPOSITORY LAYOUT

      .
      ├── main.cpp CLI, trace loop, demand paging, replacement, logging
      ├── page_table.{h,cpp} PageTable config, masks/shifts, summary entry counting
      ├── page_node.{h,cpp} Tree node walk/insert, per-level VPN extraction
      ├── map.{h,cpp} Leaf mapping entry (VPN→PFN)
      ├── log_helpers.{h,cpp} Provided logging helpers (fixed output format)
      ├── vaddr_tracereader.{h,cpp} Provided trace reader for .tr files
      ├── trace.tr / trace1.tr Sample traces
      └── Makefile
