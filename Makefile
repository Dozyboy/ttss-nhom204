# make | make test
CXX      ?= g++
ifeq ($(origin CXX),default)
CXX      := g++
endif
CXXFLAGS := -std=c++17 -O3 -march=native -fopenmp -Wall -Wextra
ifeq ($(OS),Windows_NT)
LIBS     := -static -lpsapi
EXE      := .exe
endif
HDR := $(wildcard src/*/*.hpp)
BIN := build/dot$(EXE) build/search$(EXE) build/test_dot$(EXE) build/test_search$(EXE)

all: $(BIN)

build/dot$(EXE): src/dot/main.cpp src/dot/dot.cpp $(HDR) | build
	$(CXX) $(CXXFLAGS) src/dot/main.cpp src/dot/dot.cpp -o $@ $(LIBS)
build/search$(EXE): src/search/main.cpp $(HDR) | build
	$(CXX) $(CXXFLAGS) $< -o $@ $(LIBS)
build/test_dot$(EXE): tests/test_dot.cpp src/dot/dot.cpp $(HDR) | build
	$(CXX) $(CXXFLAGS) tests/test_dot.cpp src/dot/dot.cpp -o $@ $(LIBS)
build/test_search$(EXE): tests/test_search.cpp $(HDR) | build
	$(CXX) $(CXXFLAGS) $< -o $@ $(LIBS)
build:
	mkdir build

test: $(BIN)
	./build/test_dot
	./build/test_search

.PHONY: all test
