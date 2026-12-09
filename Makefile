CXX := g++ 
CC := gcc
CXXFlAGS := -std=c++17 -Wall -Wextra
CFLAGS := -std=c11

GLAD_INC := ./glad_output/include
GLAD_SRC := ./glad_output/src/gl.c

SDL_CFLAGS := $(shell sdl2-config --cflags) 
SDL_LIBS := $(shell sdl2-config --libs)

INCLUDES := -I$(GLAD_INC) $(SDL_CFLAGS)
LIBS := $(SDL_LIBS) -lSDL2 -lSDL2_gfx -lGL -ldl -lm

TARGET := PerlinWaterSim
SRCS := window.cpp $(GLAD_SRC)

.PHONY: all debug release clean

all: debug

debug:
	$(CXX) $(CXXFLAGS) -g -O0 -DDEBUG $(INCLUDES) $(SRCS) $(LIBS) -o $(TARGET)

release:
	$(CXX) $(CXXFLAGS) -O2 -DNDEBUG $(INCLUDES) $(SRCS) $(LIBS) -o $(TARGET)

clean:
	rm -f $(TARGET)

 
