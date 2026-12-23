CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic
CPPFLAGS = -Iinclude

PROGRAMS = director cashier technician visitor
TARGETS = $(addprefix bin/,$(PROGRAMS))
HEADERS = $(wildcard include/*.h)

.PHONY: all clean

all: $(TARGETS)

bin/%: src/%.cpp $(HEADERS) | bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

bin:
	mkdir -p bin

clean:
	rm -f $(TARGETS)
