# Snake (raylib) - simple Makefile for Windows (w64devkit/MinGW) and Linux.
# Compiles every .c file in this folder.
#   Windows:  mingw32-make        then  ./snake.exe
#   Linux:    make                then  ./snake

PROJECT_NAME ?= snake
RAYLIB_PATH  ?= C:/raylib/raylib
COMPILER_PATH ?= C:/raylib/w64devkit/bin

CC = gcc
CFLAGS = -Wall -std=c99 -D_DEFAULT_SOURCE -Wno-missing-braces -O1 -g
INCLUDE_PATHS = -I. -I$(RAYLIB_PATH)/src
LDFLAGS = -L. -L$(RAYLIB_PATH)/src

ifeq ($(OS),Windows_NT)
    export PATH := $(COMPILER_PATH);$(PATH)
    MAKE = mingw32-make
    EXT = .exe
    LDLIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
    ifneq (,$(findstring sh,$(notdir $(SHELL))))
        RM_CMD = rm -f *.o $(PROJECT_NAME).exe test_logic.exe
    else
        RM_CMD = del /Q *.o $(PROJECT_NAME).exe test_logic.exe 2>nul
    endif
else
    RAYLIB_PATH = /usr/local
    INCLUDE_PATHS = -I. -I/usr/local/include
    LDFLAGS = -L. -L/usr/local/lib
    LDLIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    RM_CMD = rm -f *.o $(PROJECT_NAME) test_logic
endif

SRC  = $(wildcard *.c)
OBJS = $(SRC:.c=.o)

.PHONY: all clean test

all: $(PROJECT_NAME)$(EXT)

$(PROJECT_NAME)$(EXT): $(OBJS)
	$(CC) -o $@ $(OBJS) $(CFLAGS) $(LDFLAGS) $(LDLIBS)

%.o: %.c
	$(CC) -c $< -o $@ $(CFLAGS) $(INCLUDE_PATHS)

test: tests/test_logic.c game.c snake.c food.c highscore.c
	$(CC) $(CFLAGS) -I. tests/test_logic.c game.c snake.c food.c highscore.c -o test_logic$(EXT)
	./test_logic$(EXT)

clean:
	$(RM_CMD)
	@echo Cleaning done

