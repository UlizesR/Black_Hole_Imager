# Black Hole Imager Makefile
# Compiles with C++20 and OpenMP support

CXX      := clang++
CXXFLAGS := -std=c++20 -O3 -Wall -march=native

# Include paths
INCLUDES := -I . -I ./src -I ./external/stb -I ./external/glm

# Source and output
SRC      := main.cpp
TARGET   := main

# OpenMP flags
# macOS: brew install libomp (keg-only, use paths below)
# Linux: OpenMP is usually built into gcc/clang
UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)
ifeq ($(UNAME_S),Darwin)
    # Apple Silicon: /opt/homebrew; Intel: /usr/local
    ifeq ($(UNAME_M),arm64)
        LIBOMP_PREFIX := /opt/homebrew/opt/libomp
    else
        LIBOMP_PREFIX := $(shell brew --prefix libomp 2>/dev/null || echo /usr/local/opt/libomp)
    endif
    OMPFLAGS := -Xpreprocessor -fopenmp -I$(LIBOMP_PREFIX)/include
    OMPLIBS  := -L$(LIBOMP_PREFIX)/lib -lomp
else
    OMPFLAGS := -fopenmp
    OMPLIBS  := -fopenmp
endif

.PHONY: all clean run omp

# Default: build with OpenMP
all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(OMPFLAGS) $(INCLUDES) $(SRC) -o $(TARGET) $(OMPLIBS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) main_debug *.png

# Build without OpenMP (if libomp not installed on macOS)
no-omp: $(SRC)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRC) -o $(TARGET) $(OMPLIBS)
