CXX      ?= x86_64-w64-mingw32-g++
CXXFLAGS ?= -std=c++11 -fexec-charset=GBK -O2 -Wall -Wextra
LDFLAGS  ?= -mwindows -static-libgcc -static-libstdc++
LDLIBS   ?= -luser32 -lgdi32

TARGET := dist/ClassRollCall.exe
SRC    := src/main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	@mkdir -p dist
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $< -o $@ $(LDLIBS)

clean:
	rm -rf dist

.PHONY: all clean
