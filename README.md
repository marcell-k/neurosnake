# neurosnake

A terminal snake game, plus a neural network trained with CMA-ES to play it.

## Commands

```sh
make neurosnake       # build the playable game
make train            # build the trainer (writes best_theta.bin)
make watch            # build the AI viewer (reads best_theta.bin)
make clean            # remove binaries and object files

./neurosnake [seed]   # play (hjkl to move, q to quit)
./train [gens]        # train weights with CMA-ES
./watch [seed]        # watch the trained network play
```
