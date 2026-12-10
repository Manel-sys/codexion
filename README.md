*This project has been created as part of the 42 curriculum by manferre.*

# Codexion

## Description

Codexion is a concurrency simulation written in C with POSIX threads, built on the
classic dining philosophers problem.

A number of **coders** sit around a circular table in a co-working hub. Between each
pair of neighbours lies one **USB dongle**, so there are as many dongles as coders. To
compile, a coder must hold **two dongles at the same time**: the one on their left and
the one on their right. Each coder repeats the same cycle:

1. take both dongles,
2. **compile** for `time_to_compile` ms,
3. release both dongles and **debug** for `time_to_debug` ms,
4. **refactor** for `time_to_refactor` ms,
5. request the dongles again.

A coder who does not *start* a compile within `time_to_burnout` ms of the start of their
previous compile (or of the simulation) **burns out**, and the simulation stops. It also
stops when every coder has compiled at least `number_of_compiles_required` times.

On top of the classic problem, Codexion adds:

- a **cooldown**: a released dongle cannot be taken again for `dongle_cooldown` ms;
- **fair arbitration**: when several coders want the same dongle, the dongle decides who
  gets it according to a scheduler, either **FIFO** (arrival order) or **EDF** (earliest
  burnout deadline first);
- a **monitor thread** that detects a burnout within 10 ms and stops the simulation;
- a **priority queue (binary heap)** per dongle, implemented from scratch, to hold the
  waiting requests.

The goal is to share a scarce resource between threads with no deadlock, no data race,
no lost wakeup and, under EDF, no starvation whenever the parameters make that possible.

## Instructions

### Compilation

```sh
make        # builds the ./codexion executable
make clean  # removes the object files
make fclean # removes the object files and the executable
make re     # fclean + all
```

The project is compiled with `cc -Wall -Wextra -Werror -pthread`. Sources are in `src/`
and the header is in `includes/`.

### Usage

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Meaning | Accepted values |
|---|---|---|
| `number_of_coders` | number of coders (and of dongles) | 1 to 200 |
| `time_to_burnout` | ms allowed between two compile starts | ≥ 1 |
| `time_to_compile` | duration of a compile, in ms | ≥ 1 |
| `time_to_debug` | duration of debugging, in ms | ≥ 1 |
| `time_to_refactor` | duration of refactoring, in ms | ≥ 1 |
| `number_of_compiles_required` | the simulation stops once every coder has compiled this many times | ≥ 1 |
| `dongle_cooldown` | ms a dongle stays unavailable after being released | ≥ 0 |
| `scheduler` | arbitration policy | `fifo` or `edf` |

Every argument must be a plain decimal integer that fits in an `int`: no sign, no leading
zeros, no other characters. Anything else is rejected with an error message on `stderr`,
and the program exits with status 1. The 200-coder limit is a deliberate choice, to keep
the number of threads reasonable.

### Output

Each state change is printed on its own line, as `timestamp_in_ms coder_id message`:

```
0 2 has taken a dongle
0 2 has taken a dongle
0 2 is compiling
200 2 is debugging
400 2 is refactoring
...
1505 4 burned out
```

Timestamps are in milliseconds since the start of the simulation.

### Examples

```sh
./codexion 5 800 200 200 200 3 50 edf    # everyone compiles 3 times, nobody burns out
./codexion 4 410 200 100 100 10 0 edf    # tight but feasible, nobody burns out
./codexion 5 410 200 100 100 10 0 edf    # infeasible, a coder burns out at 410
./codexion 1 800 200 200 200 5 0 fifo    # a single coder has one dongle and burns out
```

### Knowing whether parameters are feasible

With `N` coders, `C` = compile, `D` = debug, `R` = refactor, `K` = cooldown and
`B` = burnout:

| Coders | Feasible when `B` is greater than |
|---|---|
| 1 | never (there is only one dongle) |
| even | `max(C + D + R, 2 × (C + K))` |
| odd | `max(C + D + R, 3 × (C + K))` |

Neighbours cannot compile together, so the table works in rounds of `C + K`: two rounds
for everyone to get a turn with an even number of coders, three with an odd number. These
are the limits for a scheduler that hands out dongles as soon as they are available, like
this one. Leave about 10 ms of margin for OS scheduling. Under **EDF** the program never
lets a coder burn out when these conditions hold. Under **FIFO** a coder can still burn
out on feasible parameters, because FIFO serves requests in arrival order whatever the
deadlines.

### Checking memory and threads

```sh
valgrind --leak-check=full --show-leak-kinds=all ./codexion 5 800 200 200 200 3 50 edf
valgrind --tool=helgrind ./codexion 4 800 200 200 200 3 50 fifo
```

Valgrind slows the program down a lot, so use generous timings when running under it.
Recent versions of glibc make helgrind print a *"pthread_cond_{signal,broadcast}:
dubious: associated lock is not held"* warning from **inside** `pthread_cond_timedwait`.
That is a known false positive of the tool, not a problem in this code.

## Design overview

| File | Role |
|---|---|
| `main.c` | parse → init → start threads → queue the first requests and open the start gate → join → clean up |
| `parser.c`, `errors.c` | argument validation and error messages |
| `init.c`, `cleanup.c` | allocation and initialisation of coders, dongles, mutexes and condition variables, and their release (including after a partial failure) |
| `threads.c` | creation of the coder and monitor threads, joining, and cleanup if a `pthread_create` fails |
| `heap_1.c`, `heap_2.c` | the binary heap (priority queue) and the scheduling comparison |
| `coder.c` | the coder routine, request submission, and the first requests pushed by `main` before the start |
| `coder_take.c` | waiting for and taking both dongles |
| `coder_actions.c` | compiling, releasing the dongles, debugging and refactoring |
| `monitor.c` | burnout detection and the "everyone is done" check |
| `sync.c` | start gate (including pushing the first requests before opening it), tickets, coder notifications |
| `log.c` | serialized logging: single state lines, the grouped "take and compile" lines, and the burnout line |
| `time_utils.c` | time functions and the stop flag |

### Requests, tickets and the scheduler

When a coder wants to compile, it builds **one request** containing:

- a pointer to the coder,
- its **deadline**: `last_compile_start + time_to_burnout`,
- a **ticket**: a unique number giving the arrival order. A coder's **first** request
  is built and queued by the main thread with a fixed ticket (see *Ordering the first
  requests* below). Every later request is made by the coder itself at the end of its
  cycle and takes the next number from a global counter.

The same request is inserted into the heaps of **both** of the coder's dongles, while
both dongle mutexes are held, so it appears in both queues at once. Each heap orders its
requests with a single comparison function:

- **FIFO:** the smaller ticket first (the earlier request).
- **EDF:** the earlier deadline first. **Tie-breaker:** if two deadlines are equal, an
  *even-numbered* coder goes before an *odd-numbered* one. If both have the same parity,
  the smaller ticket wins.

The parity tie-breaker matters at the start, when every coder has the same deadline.
Ordering only by ticket made neighbours wait behind each other in long chains, and only
one coder compiled at a time. With the parity rule, all even coders compile first, then
all odd coders, and the deadlines keep the two groups alternating after that. Whatever
the scheduler, the order is **strict**: two different requests are never equal, because
the tickets are unique.

All of the scheduling policy is in that single comparison function. Switching FIFO for
another policy (for example LIFO) only means changing the comparison and the parser.

### Ordering the first requests

All the coders leave the start gate at the same moment, so their first requests arrive
together. If those first tickets were handed out in whatever order the threads happened
to run, they would often **increase around the table** (coder 1, then 2, then 3...). Under
FIFO, each coder would then be behind one of its neighbours, who is itself waiting behind
the next one: a chain in which **only one coder compiles per round**. Because a coder that
has just compiled goes to the back of the line, the chain renews itself every round. With
`./codexion 5 3000 200 200 200 10 400 fifo`, a coder could be skipped four rounds in a
row (5 × 600 ms = 3000 ms) and burn out, even though these parameters are generous.

To prevent this, each coder's **first** request uses a **fixed ticket**, with
even-numbered coders first, then odd-numbered coders:

| Coders | First tickets of coders 1, 2, 3, 4, 5, ... |
|---|---|
| 4 | 2, **0**, 3, **1** |
| 5 | 2, **0**, 3, **1**, 4 |
| 200 | 100, **0**, 101, **1**, 102, **2**, ... |

- The first tickets are exactly `0` to `number_of_coders - 1`, each used once. The global
  ticket counter starts at `number_of_coders`, so no ticket is ever given twice.
- **The main thread queues every first request before the start.** In `begin_sim`, after
  setting the start time and every coder's `last_compile`, and **before** opening the
  start gate, `submit_first_requests` builds each coder's first request (deadline
  `start_time + time_to_burnout`, its fixed ticket) and pushes it into the heaps of both
  of the coder's dongles. All coder threads are still asleep at the gate, so every queue
  is complete before any coder can try to take a dongle.
- Each coder then goes straight to waiting for its dongles, and submits its next request
  at the **end** of each cycle, after refactoring.
- Every even coder is first in line on both of its dongles (both neighbours are odd, with
  larger tickets), so all even coders compile first and odd coders next. The table starts
  in the same two-group pattern as EDF with the parity tie-breaker, and no chain forms.
  Tested with 5 coders, 30 runs per scheduler: the first round was coders 2 and 4 in
  every run, under FIFO and under EDF.
- This is still FIFO: requests that arrive together are simply ordered by a fixed rule
  instead of by thread scheduling. Every later request uses the counter, in strict
  arrival order.

**Why the main thread queues them.** If each coder submitted its own first request after
leaving the gate, a coder whose thread happened to run first could find nobody else in
its dongles' queues yet and take them straight away, before its neighbours had queued.
The start would then depend on thread scheduling again. Queuing every first request
before the gate opens removes that possibility.

**Locking.** `begin_sim` first sets each `last_compile` under that coder's mutex and
unlocks it, then pushes the requests under the two dongle mutexes (lower index first).
A coder mutex and a dongle mutex are never held at the same time. Building the request
needs no coder mutex: the deadline uses `start_time` directly, and the ticket only depends
on the coder's ID. With a single coder, no request is pushed (`low == high`, and the
single coder never uses the queues).

**After the start.** A coder only competes for a dongle once it has submitted a request.
A neighbour that is still debugging or refactoring is not asking for anything, so a
waiting coder can take a shared dongle without competing with it. When a cooldown ends in
the same millisecond as a neighbour finishes refactoring, which coder gets there first
depends on thread scheduling. On feasible parameters this can change the order of the
rotation, but not whether anyone burns out.

## Blocking cases handled

### Deadlock prevention (Coffman's conditions)

A deadlock requires four conditions at the same time: **mutual exclusion**, **hold and
wait**, **no preemption** and **circular wait**. Mutual exclusion and no preemption are
part of the problem (a dongle belongs to one coder at a time and is never taken away
mid-compile), so the design breaks the other two, at both levels where threads can wait.

**Owning dongles**

- **No hold and wait.** A coder takes **both dongles in one step, or neither**. In
  `try_take`, with both dongle mutexes locked, the coder checks that on **both** dongles
  its request is first in the queue, the dongle is not held and the cooldown is over. If
  all of that is true, it pops its request from both heaps and marks both dongles as held
  before unlocking. Otherwise it takes nothing. A coder never holds one dongle while
  waiting for the other.
- **No circular wait.** Each request has the same key in both queues, and keys are
  unique, so there is always one waiting request with the smallest key overall. That
  request is first on both of its dongles and can proceed as soon as they are free and
  cooled down. Someone can always move.

**Locking mutexes**

Every pair of mutexes that can be held together is always locked in the same order, so
no cycle of threads waiting on mutexes can form:

- two dongle mutexes: always the **lower-index** dongle first (`low`, then `high`),
  including for the last coder, whose right dongle is dongle 0. For every coder except
  the last, the lower-index dongle is the left one. For the last coder, the left dongle
  is N−1 and the right dongle is 0, so it locks dongle 0 first, against its
  left-to-right order. If every coder locked its left dongle first, all of them could
  lock one mutex at the same moment and wait for the next one around the table: a
  circular wait. Locking in increasing index order means the last coder competes with
  coder 1 for dongle 0 first. The loser waits without holding anything, so no cycle can
  form;
- a **dongle mutex and a coder mutex are never held at the same time** (for example,
  `release_dongles` unlocks both dongles **before** notifying the neighbours);
- `log_mutex` before `stop_mutex`, and a coder's mutex before `stop_mutex`, never the
  reverse. `stop_mutex` is always the innermost lock;
- `start_mutex` and `tickets_mutex` are always held alone.

### Starvation prevention

- **EDF** always serves, on each dongle, the waiting coder closest to burning out.
- The **parity tie-breaker** prevents the long waiting chains that equal deadlines would
  otherwise create, so the table really alternates between two groups of coders (three
  rounds with an odd number of coders).
- **Every new request gets a new ticket and a new deadline.** A coder who has just
  compiled goes behind a neighbour who has been waiting, under FIFO (later ticket) and
  under EDF (later deadline).
- The **fixed first tickets** (even coders first), queued by the main thread before the
  start gate opens, stop FIFO from starting in a chain where only one coder compiles per
  round, and make the start the same in every run (see *Ordering the first requests*).

Tested under EDF on feasible parameters (4, 5, 20, 50, 100, 199 and 200 coders, including
values a few milliseconds above the feasibility limit): no burnout. With the fixed first
tickets, `./codexion 5 3000 200 200 200 10 400 fifo` completed without a burnout in 20
runs out of 20 (it burned out in 2 runs out of 15 before), and
`./codexion 4 410 200 100 100 10 0 fifo` in 5 out of 5 (2 burnouts out of 5 before).

FIFO still does not guarantee liveness in every case: it serves requests in arrival order
whatever the deadlines, so a coder close to its deadline waits behind a neighbour with an
older ticket, and a waiting coder can still be held up by a neighbour who is itself
waiting (head-of-line blocking). The subject only requires liveness under EDF.

### Cooldown handling

When a coder releases its dongles, it records `cooldown_end = now + dongle_cooldown` on
both of them. A dongle can only be taken once `now >= cooldown_end`. Nobody sends a
signal when a cooldown ends, because time passing is not an event, so when the only
thing stopping a coder is a cooldown, `try_take` returns the moment **both** cooldowns
are over (`retry_at`). The coder then sleeps with `pthread_cond_timedwait` until exactly
that moment, which avoids both busy waiting and late pick-ups.

### Precise burnout detection

The monitor thread loops every 0.5 ms. For each coder, it reads `last_compile` under that
coder's mutex and compares it with the current time. If
`now - last_compile >= time_to_burnout`, it calls `log_burnout`. A burnout is therefore
detected at most about 0.5 ms late, and in tests it is printed at exactly
`time_to_burnout` (for example `410 1 burned out` for a 410 ms limit), well within the
10 ms requirement. `last_compile` is updated under the coder's mutex at the moment
compiling starts, before the `is compiling` line is printed.

### Log serialization

All output goes through three functions in `log.c`, and each one prints while holding
`log_mutex`:

- `log_state` prints a single state line (`is debugging`, `is refactoring`, and the one
  `has taken a dongle` of a single coder). It locks `log_mutex`, checks the stop flag,
  reads the timestamp, prints the line and unlocks.
- `log_compile` prints the two `has taken a dongle` lines **and** the `is compiling` line
  **together**, under a **single** lock of `log_mutex`, with one stop check and one
  timestamp.
- `log_burnout` sets the stop flag and prints the `burned out` line.

With three separate calls, another coder could print between them, so a coder's
`is compiling` line could end up preceded by another coder's `has taken a dongle` lines
(for example `4 taken, 4 taken, 2 taken, 2 taken, 2 compiling, 4 compiling`). Printing
the group under one lock prevents that. As a result:

- two messages can never be mixed on one line;
- every `is compiling` line is **immediately preceded by exactly two `has taken a dongle`
  lines for the same coder**, with nothing from another coder in between. Checked on
  `./codexion 5 2000 200 200 200 7 0 edf`: with separate calls, groups were split in
  2 runs out of 3; with `log_compile`, in 0 runs out of 5;
- the group is printed completely or not at all: a lone `has taken a dongle` can never
  appear just before `burned out`;
- timestamps never go backwards, because the time is read while holding the lock;
- **nothing is printed after `burned out`**: `log_burnout` sets the stop flag **and**
  prints the burnout line while holding `log_mutex`, and every later `log_state` or
  `log_compile` call sees the stop flag and prints nothing.

`log_burnout` also prints nothing if the simulation has already stopped (for example
because every coder finished), so it can never print a late burnout.

### Lost wakeups

A coder waiting for dongles checks them under the dongle mutexes but sleeps on its own
condition variable. A neighbour could release a dongle in between, and a signal sent when
nobody is sleeping is lost. The `should_recheck` flag prevents this: the coder clears it
**before** checking, `notify_coder` sets it to 1, and the coder only goes to sleep if it
is still 0. A notification therefore either wakes a sleeping coder or is seen before the
coder falls asleep.

### Single coder

With one coder there is a single dongle, and `low == high`. No first request is queued
for it. The coder takes the dongle, prints `has taken a dongle` once, and waits on its condition variable until the monitor declares
the burnout at `time_to_burnout` and wakes it so it can exit.

### Clean shutdown and error handling

- When the simulation ends, the monitor wakes every coder (`notify_coder`). Every wait
  loop checks the stop flag, so every thread exits and `pthread_join` returns.
- If a `pthread_create` fails, `main` sets the stop flag, opens the start gate so the
  coders already created can leave it and exit immediately, joins **only** the threads
  that exist, frees everything and exits with status 1. Opening the gate also queues the
  first requests, which is harmless: no coder uses them, and the heaps are freed with
  everything else.
- If an initialisation step fails (`malloc`, `pthread_mutex_init`, `pthread_cond_init`),
  only what was already created is destroyed and freed, using counts of how far
  initialisation got.
- Every early return unlocks the mutexes it holds. Mutexes and condition variables are
  only destroyed after every thread has been joined.

## Thread synchronization mechanisms

### Threads

- **One thread per coder** (`coder_routine`), which receives a pointer to its own
  `t_coder`.
- **One monitor thread** (`monitor_routine`), which receives the shared `t_sim`.
- The **main thread** creates them, queues the first requests, opens the start gate and
  joins them all.

There are no global variables: every thread reaches the shared state through its pointer
to `t_sim`.

### Mutexes (`pthread_mutex_t`)

| Mutex | Protects | Used by |
|---|---|---|
| `t_dongle.mutex` (one per dongle) | `held`, `cooldown_end` and the dongle's heap | the two coders sharing the dongle |
| `t_coder.mutex` (one per coder) | `last_compile`, `cnt_compiles`, `should_recheck` | the coder, the monitor (reads the times and counts), the neighbours (notifications) |
| `start_mutex` | `start_flag` | main, every coder and the monitor at the start gate |
| `stop_mutex` | `stop_flag` | the monitor and main (write), every thread (read) |
| `tickets_mutex` | the global ticket counter | every coder when making a request |
| `log_mutex` | standard output, and "check stop then print" (one line, or the whole take-and-compile group) | every coder and the monitor |

A dongle mutex is only held for the short time needed to read or change that dongle's
state, not for the whole compile. Owning a dongle is represented by the `held` flag. This
way the neighbour can still join the dongle's queue while the dongle is in use.

### Condition variables (`pthread_cond_t`)

| Condition variable | Paired with | Who waits | Who wakes it |
|---|---|---|---|
| `cond` (one per coder) | the coder's mutex | that coder: while waiting for dongles, while compiling, debugging or refactoring, and as a single coder waiting for the end | a neighbour releasing a shared dongle and the monitor stopping the simulation (both through `notify_coder`), or a timeout |
| `start_cond` | `start_mutex` | every coder and the monitor | `begin_sim` (`pthread_cond_broadcast`) |

Each coder has **its own** condition variable, rather than one per dongle, because a
coder waits for **two** dongles and a thread can only wait on one condition variable at a
time. Whoever changes something a coder cares about wakes that coder directly.

Activities (compile, debug, refactor) are timed with `pthread_cond_timedwait` on the
coder's condition variable, until an **absolute** end time. If a neighbour's notification
wakes the coder early, it goes back to sleep until the same end time, so the activity
keeps its exact duration. If the monitor wakes it because the simulation has stopped, it
leaves at once.

### Custom events

- **Start gate** (`start_mutex` + `start_cond` + `start_flag`): every thread waits until
  main has created all threads, set the start time and queued every coder's first
  request, so everyone starts at the same moment, with valid timestamps and complete
  queues.
- **Coder notification** (`notify_coder`: coder mutex + `should_recheck` + coder
  condition variable): a "something changed, check again" event that cannot be lost, even
  if it arrives before the coder starts waiting.
- **Stop event** (`stop_flag` + waking every coder): set once by the monitor (or by main
  if thread creation fails), and checked by every loop, sleep and log call.

### How race conditions are prevented: examples

- **Two coders taking the same dongle.** Checking whether a dongle is free and marking it
  as held happen in one locked section in `try_take`, so a neighbour cannot slip in
  between the check and the take.
- **The monitor reading a burnout time while it changes.** The coder writes
  `last_compile`, and the monitor reads it, under the coder's mutex. The monitor never
  sees a half-written or stale value.
- **Two requests getting the same ticket.** Reading and increasing the ticket counter is
  done in one section locked by `tickets_mutex`.
- **A message printed after a burnout.** The stop flag is set and the burnout line is
  printed under `log_mutex`, and every other message checks the flag under that same
  mutex.
- **Another coder's lines inside a take-and-compile group.** `log_compile` prints the two
  `has taken a dongle` lines and `is compiling` under one lock, so no other line can be
  printed between them.

### Communication between coders and the monitor

Coders and the monitor never talk to each other directly. They only share state through
protected variables:

- **coder → monitor:** `last_compile` and `cnt_compiles`, written by the coder and read
  by the monitor, both under the coder's mutex;
- **monitor → coders:** `stop_flag`, written under `stop_mutex` (and `log_mutex` for a
  burnout), followed by `notify_coder` on every coder, which sets `should_recheck` and
  signals each coder's condition variable while holding that coder's mutex, so no coder
  can miss the end of the simulation.

## Technical choices

- **Taking both dongles at once.** This is why each coder's two `has taken a dongle`
  lines and its `is compiling` line have the same timestamp and are printed together by
  `log_compile`, unlike the subject's example, where the two takes are a few milliseconds
  apart. It is a deliberate choice that removes hold-and-wait: the coder really does take
  both dongles and start compiling in one step.
- **A compile is counted when it finishes.** `cnt_compiles` is increased after the full
  `time_to_compile`, so the simulation stops once the last coder *finishes* its last
  required compile.
- **The heap** is a binary heap with a fixed capacity of 2 per dongle (only two coders
  can ever ask for a given dongle, with one request each). It is still written for any
  capacity.
- **Time** is measured with `gettimeofday` in milliseconds since the epoch, stored in
  `long`. Arguments are `int`. Times are only converted to `struct timespec` when calling
  `pthread_cond_timedwait`.

## Resources

### References

- [POSIX Threads Programming (Lawrence Livermore National Laboratory)](https://hpc-tutorials.llnl.gov/posix/)
- Linux manual pages: `pthread_mutex_lock(3p)`, `pthread_cond_wait(3p)`,
  `pthread_cond_timedwait(3p)`, `pthread_create(3)`, `gettimeofday(2)`
- [Dining philosophers problem (Wikipedia)](https://en.wikipedia.org/wiki/Dining_philosophers_problem)
- E. G. Coffman, M. Elphick, A. Shoshani, *System Deadlocks*, ACM Computing Surveys,
  1971: the four necessary conditions for deadlock
- [Earliest deadline first scheduling (Wikipedia)](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
- [Binary heap (Wikipedia)](https://en.wikipedia.org/wiki/Binary_heap)

### How AI was used

An AI assistant (Claude) was used throughout the project as a tutor and reviewer:

- **Understanding the subject and designing the solution:** discussing how to take two
  dongles without hold-and-wait, Coffman's conditions, lock ordering, how condition
  variables and lost wakeups work.
- **Explanations of C and pthreads concepts:** `pthread_cond_wait` versus `pthread_cond_timedwait`,
  `struct timespec`, `pthread_mutex_t` and `pthread_cond_t`.
- **Code review:** most of the code was written by me and reviewed by the AI, which
  pointed out bugs (for example an inverted condition, a mutex left locked on an early
  return, an uninitialised pointer, wrong overflow checks in the parser) and Norm errors,
  which I then fixed.
- **Testing:** the AI ran the program on many parameter sets, under valgrind and
  helgrind. It found the EDF starvation problem with equal deadlines and suggested the
  parity tie-breaker, and it derived the feasibility rule given above.
