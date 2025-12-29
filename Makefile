CXX=g++
CXXFLAGS=-std=c++11 -O3 -DRelease
LDFLAGS=
SRC=Graph.cpp main.cpp
INC=Graph.hpp
BIN=bfds_order

all: $(BIN)

$(BIN): $(SRC) $(INC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(BIN) $(LDFLAGS)

clean:
	rm -f $(BIN) *.o
