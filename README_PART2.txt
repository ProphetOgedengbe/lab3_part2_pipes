
# Lab 3 (Part 2): Shared Memory — Strict Alternation

## Build
```bash
gcc -Wall -Wextra -O2 -o shm_bank shm_bank.c
```

## Run
```bash
./shm_bank
```

## Behavior
- Two shared integers in one System V shared memory segment:
  - `BankAccount` (balance), `Turn` (0 = Dad, 1 = Student).
- Parent and child each loop 25 times.
- Parent:
  - Sleeps 0–5s, waits for `Turn == 0`.
  - If balance ≤ 100, attempts a deposit of a random amount (0–100).
    - Even amount → deposit; odd → no deposit.
  - Otherwise prints “Thinks Student has enough Cash”. Sets `Turn = 1`.
- Child:
  - Sleeps 0–5s, waits for `Turn == 1`.
  - Requests random amount (0–50).
  - If ≤ balance → withdraws; else prints “Not Enough Cash”. Sets `Turn = 0`.

Clean-up: parent waits for child, detaches and removes the shared memory.
