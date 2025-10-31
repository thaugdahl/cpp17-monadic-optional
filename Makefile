.PHONY: clean


CXX:=clang++

CXXFLAGS=-Wall -Wextra -Wpedantic

ifeq ($(BUILD), Release)
	CXXFLAGS+= -O2
else
	CXXFLAGS+= -O0 -g
endif

main: main.cpp
	$(CXX) main.cpp $(CXXFLAGS) -o main

main.S: main.cpp
	$(CXX) main.cpp $(CXXFLAGS) -S -o main

clean:
	-rm main main.S
