# Linux processes: ring, swimming pool and CPU scheduling

Three small C programs from my system programming course at UIR (third year, 2025/2026). In December 2026 I tested them again, found two real bugs and corrected them.

| Program | What it shows |
|---|---|
| `anneau` | `n` processes connected in a ring with pipes: counting, passing a message, adding PIDs, electing a leader |
| `piscine` | Swimmers sharing a few baskets and cabins with semaphores, and a deadlock when the order is wrong |
| `ordonnancement` | FIFO, SJF, SRTF and Round Robin on the same four processes |

The comments and messages are in French, like the course.

## Run it

You need Linux, `gcc` and `make`.

```bash
make
bin/anneau 5
bin/piscine 5 3 12
bin/piscine 1 2 6 --mauvais-ordre
bin/ordonnancement 2
make test
```

## Bug 1: semaphores that limited nothing

The semaphores were global variables, and the program then called `fork()`. After a fork, each process has its own copy of the variables, so each swimmer had a private set of baskets. Nobody ever waited.

I missed it because each swimmer printed its own counter, which always looked correct. Counting across all the lines shows the problem:

| 2 baskets, 1 cabin, 6 swimmers | Most baskets used at once | Most cabins used at once |
|---|---|---|
| Original | 6 | 6 |
| Corrected | 2 | 1 |

The semaphores and counters are now in memory shared with `mmap(MAP_SHARED)`. The tests recount from the output instead of trusting the program's own summary.

## Bug 2: processes killed at the end of the election

With 5 processes, the elected one left the ring first. The others kept writing to a closed pipe and 4 out of 5 were killed by `SIGPIPE` (signal 13). The program still printed that everything had finished properly, because it never looked at how its children ended.

Now the elected process sends a second message around the ring so that everyone knows the result and stops. The parent checks the exit status of every child. The original also crashed with more than 100 processes, so the argument is now checked.

## The deadlock

With `--mauvais-ordre`, a swimmer takes a cabin first and then waits for a basket. If the others hold all the baskets and need a cabin to leave, everybody waits. The program gives up after 3 seconds and shows who is blocked. Taking the basket first avoids it.

## Scheduling results

Average waiting time, with a quantum of 2 for Round Robin:

| | FIFO | SJF | SRTF | RR |
|---|---|---|---|---|
| All arrive at 0 | 7.50 | 3.75 | 3.75 | 7.25 |
| Arrive at 0, 2, 4, 5 | 4.75 | 4.00 | 3.00 | 5.00 |

For the course I used an online simulator. The C version was added in December 2026. The expected values in the tests were worked out separately from the schedules.

## Files

- `original/`: the two programs as I handed them in, bugs included
- `src/`: corrected versions
- `tests/`: 32 checks, run with `make test`
- `results/`: raw output before and after

## Limits

- `anneau` accepts 2 to 100 processes. The sum of PIDs is stored in an `int`.
- `piscine` detects a deadlock with a timeout. It does not prevent one.
- The scheduling example always uses the four processes given in the exercise.

Built with the help of AI tools.
