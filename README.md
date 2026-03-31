# Poor Student / Dear Old Dad — IPC with Semaphores

**Author:** Aayushka Budhathoki  
**Name:** Project 2: (Part 1) - Processes Synchronization Using Semaphores

---

## Overview

This project demonstrates interprocess communication (IPC) using POSIX shared memory
and semaphores in C. A shared `BankAccount` variable is accessed concurrently by
multiple processes — Dear Old Dad, Lovable Mom, and one or more Poor Students —
without race conditions.

---

## How It Works

A single integer (`BankAccount`) is placed in shared memory using `mmap` with
`MAP_SHARED | MAP_ANONYMOUS` so all forked processes can read and write it. A named
POSIX semaphore (`banksemaphore`) enforces mutual exclusion: any process must call
`sem_wait` before touching `BankAccount` and `sem_post` immediately after, ensuring
no two processes are ever in the critical section at the same time.

Each process runs an infinite loop, sleeps a random amount of time, then either
checks the balance or performs a deposit/withdrawal depending on a randomly generated
number.

---

## Processes

| Process | Role |
|---|---|
| **Dear Old Dad** | Deposits $0–$100 when balance < $100 (even random), or checks balance (odd random) |
| **Lovable Mom** | Always deposits $1–$125 when balance ≤ $100 |
| **Poor Student(s)** | Withdraws $0–$50 if funds available (even random), or checks balance (odd random) |

---

## Usage
```bash
gcc -o psdd shm_processes.c -lpthread

./psdd          # default: Dear Old Dad + 1 Poor Student
./psdd 1 3      # Dear Old Dad + 3 Poor Students
./psdd 2 10     # Dear Old Dad + Lovable Mom + 10 Poor Students
```

To stop the program:
```bash
ps -eaf | grep psdd
kill <parent_PID>
```

The signal handler catches `SIGINT` and `SIGTERM` and cleans up the semaphore
and shared memory before exiting.

---

## Key Concepts

- **`mmap(MAP_SHARED | MAP_ANONYMOUS)`** — creates shared memory without a backing file
- **`sem_open` / `sem_wait` / `sem_post`** — named POSIX semaphore for mutual exclusion
- **`fork()`** — creates child processes that inherit shared memory and semaphore handles
- **`srand(getpid())`** — seeds each process independently so random sequences differ
- **`signal(SIGINT, handle_signal)`** — graceful cleanup on termination

---

## Files

| File | Description |
|---|---|
| `shm_processes.c` | Main solution — submit this file |
| `example.c` | Provided reference — semaphore usage pattern |
| `shm_process.c` | Provided reference — shared memory usage pattern |
| `ref_psdd` | Provided binary — reference implementation for testing |