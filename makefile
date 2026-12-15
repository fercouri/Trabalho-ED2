CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

TARGET = programa
OBJS = main.o compressao.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

main.o: main.cpp compressao.h
	$(CXX) $(CXXFLAGS) -c main.cpp

compressao.o: compressao.cpp compressao.h
	$(CXX) $(CXXFLAGS) -c compressao.cpp

clean:
	rm -f $(OBJS) $(TARGET) programa.exe