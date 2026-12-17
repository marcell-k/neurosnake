CC = clang
CFLAGS = -std=c23 -O3 -march=native -flto -pthread -Wall -Wextra -Wpedantic
LDLIBS = -lm -pthread
SRC = main.c game.c render.c snake.c eval.c nn.c rng.c cmaes.c
OBJ = $(SRC:.c=.o)
HDR = types.h game.h snake.h render.h eval.h nn.h rng.h cmaes.h

neurosnake: $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

TRAIN_OBJ = train.o game.o snake.o eval.o nn.o rng.o cmaes.o
train: $(TRAIN_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

WATCH_OBJ = watch.o game.o render.o snake.o eval.o nn.o rng.o
watch: $(WATCH_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f neurosnake test_ask train watch $(OBJ) test_ask.o train.o watch.o

.PHONY: clean
