CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2
SOURCES = main.cpp HashTable.cpp Inventory.cpp Api.cpp Server.cpp

ifeq ($(OS),Windows_NT)
LIBS = -lws2_32
TARGET = inventory.exe
else
LIBS =
TARGET = inventory
endif

$(TARGET): $(SOURCES) $(wildcard *.h)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCES) $(LIBS)

clean:
	rm -f inventory inventory.exe
