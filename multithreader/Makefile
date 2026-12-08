CXX      := g++
CXXFLAGS := -O3 -std=c++11 -Wall

.PHONY: all clean
all: vector matrix

%: %.cpp simple-multithreader.h
	$(CXX) $(CXXFLAGS) -o $@ $< -lpthread

clean:
	rm -f vector matrix
