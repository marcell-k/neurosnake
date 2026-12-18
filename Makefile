CC = clang
EXTRA ?=
CFLAGS = -std=c23 -O3 -march=native -flto -pthread -Wall -Wextra -Wpedantic $(EXTRA)
LDLIBS = -lm -pthread
SRC = main.c game.c render.c term.c eval.c nn.c rng.c cmaes.c
OBJ = $(SRC:.c=.o)
DEPFLAGS = -MMD -MP
DBGFLAGS = -std=c23 -g -O0 -fsanitize=address,undefined -pthread -Wall -Wextra -Wpedantic $(EXTRA)
 

neurosnake: $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

TRAIN_OBJ = train.o game.o eval.o nn.o rng.o cmaes.o
train: $(TRAIN_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

WATCH_OBJ = watch.o game.o render.o term.o eval.o nn.o rng.o
watch: $(WATCH_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

clean:
	rm -f neurosnake train watch $(OBJ) train.o watch.o *.d

# Sanitizer build. Cleans first so release and debug objects never mix.
debug: clean
	$(MAKE) CFLAGS="$(DBGFLAGS)" neurosnake train watch

-include $(wildcard *.d)

.PHONY: clean debug
