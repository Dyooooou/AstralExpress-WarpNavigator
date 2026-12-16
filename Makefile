CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
ifeq ($(OS),Windows_NT)
    LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
    EXT = .exe
else
    LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

all: navigator$(EXT)

navigator$(EXT): main.c art.h analysis.h flight.c flight.h
	$(CC) $(CFLAGS) main.c flight.c -o $@ $(LIBS)

test: test_flight.c flight.c flight.h
	$(CC) $(CFLAGS) test_flight.c flight.c -o test_flight$(EXT) -lm
	./test_flight$(EXT)

run: all
	./navigator$(EXT)

.PHONY: all test run
