#include "page_node.h"


PageNode::PageNode(int depth,int levelSize){
this->depth = depth;
this->nextLevel = new PageNode*[levelSize];
for(int i = 0; i<levelSize; i++){
    (this->nextLevel)[i] = nullptr;
}
}