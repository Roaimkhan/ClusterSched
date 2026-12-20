# ClusterSched build (commands match spec section 18)
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g
SFML_LIBS = -lsfml-graphics -lsfml-window -lsfml-system

# Link the SFML libraries that match the headers GCC picks up. GCC searches
# /usr/local/include before /usr/include, so a locally installed SFML must be
# linked from its own lib directory; otherwise the system SFML 2 (the spec
# version) is used. Without this, the link fails with undefined sf:: references.
LOCAL_SFML_LIB := $(firstword $(wildcard /usr/local/lib/libsfml-graphics.* \
                   /usr/local/lib/x86_64-linux-gnu/libsfml-graphics.* \
                   /usr/local/lib64/libsfml-graphics.*))
ifneq ($(LOCAL_SFML_LIB),)
LOCAL_SFML_DIR := $(patsubst %/,%,$(dir $(LOCAL_SFML_LIB)))
SFML_LIBS = -L$(LOCAL_SFML_DIR) -Wl,-rpath,$(LOCAL_SFML_DIR) \
            -lsfml-graphics -lsfml-window -lsfml-system
endif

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
