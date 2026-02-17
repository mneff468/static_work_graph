CXX = g++
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra -pthread -Irapidjson/include
LDFLAGS = -lcurl

all: level_client level_client_seq

level_client: level_client.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

level_client_seq: level_client_seq.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f level_client level_client_seq *.o slurm-*.out slurm-*.err *.txt
