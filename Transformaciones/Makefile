CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm

TARGET = transformaciones.exe
SRC = main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(SRC) -o $(TARGET) $(CXXFLAGS) $(LIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
