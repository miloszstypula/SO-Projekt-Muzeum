CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic
CPPFLAGS = -Iinclude

.PHONY: all clean

all: bin/director

bin/director: src/director.cpp include/config.h
	mkdir -p bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

clean:
	rm -f bin/director
