CC = gcc
CFLAGS = -Wall -Wextra -O2 -Isrc
LDFLAGS = -lmingw32 -lSDL2main -lSDL2 -lSDL2_ttf -lSDL2_mixer -lm
SRC = $(wildcard src/*.c)
OUT = sigma-snake.exe

all: $(OUT)

build: all

$(OUT): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(OUT)

# Alternative without SDL2_mixer (no audio)
no-audio:
	$(CC) $(CFLAGS) -DNO_AUDIO -o $(OUT) $(SRC) -lmingw32 -lSDL2main -lSDL2 -lSDL2_ttf -lm

.PHONY: all build clean no-audio
