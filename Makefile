#Name: Carlos Reyes REDID: 131068259
# CXX Make variable for compiler
CXX=g++
# -std=c++11  C/C++ variant to use, e.g. C++ 2011
# -Wall       show the necessary warning files
# -g3         include information for symbolic debugger e.g. gdb 
CXXFLAGS=-std=c++11 -Wall -g3 -c

# object files
OBJS = log_helpers.o main.o pageTable.o pageNode.o logHelper.o vaddrTraceReader.o

# Program name
PROGRAM = pagingwithptr

# Rules format:
# target : dependency1 dependency2 ... dependencyN
#     Command to make target, uses default rules if not specified

# First target is the one executed if you just type make
# make target specifies a specific target
# $^ is an example of a special variable.  It substitutes all dependencies
$(PROGRAM) : $(OBJS)
	$(CXX) -o $(PROGRAM) $^

pageTable.o: page_node.h map.h page_table.h page_table.cpp
	$(CXX) $(CXXFLAGS) page_table.cpp

pageNode.o : map.h page_node.h page_table.h page_node.cpp
	$(CXX) $(CXXFLAGS) page_node.cpp
map.o: map.h map.cpp
	$(CXX) $(CXXFLAGS) map.cpp
logHelper.o : log_helpers.h log_helpers.cpp
	$(CXX) $(CXXFLAGS) log_helpers.cpp
vaddrTraceReader.o : vaddr_tracereader.h vaddr_tracereader.cpp
	$(CXX) $(CXXFLAGS) vaddr_tracereader.cpp

main.o : page_table.h vaddr_tracereader.h log_helpers.h main.cpp
	$(CXX) $(CXXFLAGS) main.cpp


	
clean :
	rm -f *.o $(PROGRAM)