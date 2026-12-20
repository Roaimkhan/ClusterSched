# ClusterSched build (commands match spec section 18)
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g
SFML_LIBS = -lsfml-graphics -lsfml-window -lsfml-system

all: clustersched

clustersched: src/main.cpp src/Gui.cpp src/Scheduler.cpp modules/Heap.cpp \
              modules/AVLTree.cpp modules/Graph.cpp modules/FileIO.cpp
	$(CXX) $(CXXFLAGS) src/*.cpp modules/*.cpp -o clustersched $(SFML_LIBS)

run_tests: tests/test_structures.cpp src/Scheduler.cpp modules/Heap.cpp \
           modules/AVLTree.cpp modules/Graph.cpp modules/FileIO.cpp
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined tests/test_structures.cpp \
	  src/Scheduler.cpp modules/*.cpp -o run_tests

test: run_tests
	./run_tests

gen_jobs: tools/gen_jobs.cpp
	$(CXX) $(CXXFLAGS) tools/gen_jobs.cpp -o gen_jobs
	./gen_jobs

clean:
	rm -f clustersched run_tests gen_jobs report.txt report.csv

.PHONY: all test clean
