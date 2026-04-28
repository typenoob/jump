CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -O2
LDFLAGS = -lmingw32 -lSDL2main -lSDL2 -lm
SRCS    = main.c game.c player.c physics.c level.c render.c audio.c particles.c
OBJS    = $(SRCS:.c=.o)
TARGET  = jump.exe

# On Windows MSYS2, use: mingw32-make
# On Linux/macOS, use: make

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.c game.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
