CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
ifeq ($(OS),Windows_NT)
    LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
    EXT = .exe
else
    LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

all: warp-menu$(EXT)

warp-menu$(EXT): main.c art.h analysis.h modes.h pilot.c pilot.h flight.c flight.h energy.c energy.h
	$(CC) $(CFLAGS) main.c flight.c energy.c pilot.c -o $@ $(LIBS)

test: test_flight.c flight.c flight.h energy.c energy.h pilot.c pilot.h
	$(CC) $(CFLAGS) test_flight.c flight.c energy.c pilot.c -o test_modes$(EXT) -lm
	./test_modes$(EXT)

run: all
	./warp-menu$(EXT)

.PHONY: all test run
