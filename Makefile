CC = clang
CFLAGS = -std=c23 -Wall -Wextra -Wpedantic
SRC = main.c board.c render.c snake.c
OBJ = $(SRC:.c=.o)
HDR = types.h board.h snake.h render.h

neurosnake: $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f neurosnake $(OBJ)

.PHONY: clean
