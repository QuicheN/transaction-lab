# Transaction Lab: Serializability and Concurrency Control

In this assignment you will implement three pieces of a tiny transaction scheduler:

1. A **conflict-serializability** checker.
2. A **two-phase locking (2PL)** simulator.
3. A **strict two-phase locking (strict 2PL)** simulator.

The starter code handles schedule parsing and an in-memory database. You only need to edit **`scheduler.c`**.

## Repository Layout

| File | Purpose |
|------|---------|
| `scheduler.h` / `scheduler.c` | **Your work goes here.** Declares and (will) implement the three functions below. |
| `transaction.h` / `transaction.c` | `Operation` and `Schedule` types, schedule file parsing, printing, and conflict detection. |
| `database.h` / `database.c` | A simple in-memory database that executes operations and records the order they ran in. |

## Schedule Files

A schedule is a text file with one operation per line, in the order the operations are issued:

```
# comments and blank lines are ignored
T1 R A        # transaction 1 reads A
T2 W A 5      # transaction 2 writes 5 to A
T1 W B 7
T1 C          # transaction 1 commits
T2 C
```

- Transaction ids are integers from `1` to `MAX_TSNS - 1` (15).
- Items are single uppercase letters `A`-`Z`.
- A schedule holds at most `MAX_OPS` (256) operations.

Printed, the schedule above looks like `R1(A), W2(A=5), W1(B=7), C1, C2`.

## Your Tasks

You are free to add `static` helper functions, structs, and `#include`s to `scheduler.c`. Please don't change the function signatures or the other files.

### Task 1: `is_conflict_serializable`

```c
bool is_conflict_serializable(const Schedule *s);
```

Return `true` if the schedule is conflict serializable and `false` otherwise.

Hints:
- Start by recalling what it means for two operations to *conflict*. A helper already exists for that.
- Think about what relationships between *transactions* the order of the conflicting operations gives you, and how you could record them.
- Once you have those relationships, the question becomes a familiar one about a graph.
- Not every possible transaction id appears in a schedule. Be careful about which ones you consider.

### Task 2: `two_phase_locking`

```c
ScheduleResult two_phase_locking(const Schedule *s, Database *db);
```

Simulate running the schedule under 2PL. The schedule is the order in which transactions *request* their operations, and the order in which they actually *execute* may differ. Operations that run should be executed against `db`, so `db->history` holds the order in which they really happened.

Return `DEADLOCK` if the transactions end up stuck waiting on each other, and `VALID` if every operation eventually runs.

Hints:
- You will need a lock table. Think about which lock modes exist, which are compatible with each other, and what you need to remember per item.
- Before an operation runs, its transaction needs the right lock. If it can't get it, the transaction has to wait. Think about what that means for the *later* operations of the same transaction.
- A waiting transaction may become runnable again when locks are released. Decide how and when you will retry.
- 2PL has one defining rule about when locks may be acquired and released. Make sure your simulation can't break it.
- A deadlock is a situation where no transaction can make progress. Think about how you could detect that.

### Task 3: `strict_two_phase_locking`

```c
ScheduleResult strict_two_phase_locking(const Schedule *s, Database *db);
```

Same idea as Task 2, but under *strict* 2PL. Think about what extra guarantee strictness gives and what that changes about when locks are released. Compare the `db->history` you get here with Task 2 on the same input. Is there a schedule where they differ?

## Helper Functions

### `transaction.h`

| Name | What it does |
|------|--------------|
| `Operation` | One operation: `tsn` (transaction id), `type` (`OP_READ`, `OP_WRITE`, `OP_COMMIT`), `item` (`'A'`-`'Z'`), and `value` (for writes). |
| `Schedule` | An array `ops[]` of `Operation`s plus `count`. |
| `schedule_init(s)` | Empties a schedule. |
| `schedule_append(s, op)` | Adds `op` to the end. Returns `0` on success, `-1` if the schedule is full. |
| `schedule_load(path, s)` | Reads a schedule file into `s`. Returns `0` on success, `-1` on a file or format error. |
| `op_format(op)` / `print_schedule(s)` | Print one operation or a whole schedule, e.g. `R1(A), W2(A=5), C1`. Handy for debugging. |
| `item_index(item)` | Converts `'A'`-`'Z'` to an index `0`-`25`, useful for indexing arrays with one slot per item. |
| `ops_conflict(a, b)` | `true` if the two operations conflict: different transactions, same item, at least one write. Commits never conflict. |

### `database.h`

| Name | What it does |
|------|--------------|
| `Database` | Holds `values[]` (current value of each item), `touched[]`, `committed[]` (per transaction), and `history` (a `Schedule` of every operation executed, in execution order). |
| `db_init(db)` | Resets the database. Call it before use. |
| `db_read(db, tsn, item)` | Executes a read, records it in `history`, and returns the item's value. |
| `db_write(db, tsn, item, value)` | Executes a write and records it in `history`. |
| `db_commit(db, tsn)` | Marks the transaction committed and records it in `history`. |
| `db_execute(db, op)` | Executes any `Operation` by dispatching to the three functions above. |
| `db_print_state(db)` | Prints the value of every item that was read or written, e.g. `A=5 B=7`. |

The database does **no** concurrency control of its own. It simply does what it is told, in the order it is told. Deciding what is allowed to run, and when, is your job.

## Simulation Rules

The tests compare your `db->history` exactly, so your 2PL simulations must follow these rules:

- **Locks.** A read needs a shared (S) lock and a write needs an exclusive (X) lock. S is compatible only with S. A transaction holding X on an item may also read it. A transaction may **upgrade** S to X only if it is the sole S holder. Commits need no lock.
- **Issuing.** Walk the schedule in order. If the operation's transaction already has operations waiting, append it to that transaction's FIFO wait queue. Otherwise try to run it now. If its lock can't be granted, the transaction blocks and the operation goes into its queue.
- **Retrying.** After each operation in the schedule has been issued, scan the blocked transactions in ascending transaction id. Each one runs as many of its queued operations, in order, as it can. Whenever a transaction makes progress, restart the scan from the lowest id. Stop when a full pass makes no progress.
- **2PL lock release.** A transaction reaches its *lock point* once it holds every lock that its remaining operations need. From then on, right after each of its operations runs, it releases the lock on every item it has no remaining operations on. A commit releases everything the transaction still holds.
- **Strict 2PL lock release.** A transaction releases all its locks only when it commits.
- **Deadlock.** If any operations are still waiting after the whole schedule has been issued and retried, return `DEADLOCK`. The contents of `db->history` are not checked for deadlocked schedules.

## Running the Tests

```
python3 tests/grade.py
```

This compiles `tests/driver.c` with your `scheduler.c`, runs every schedule in `tests/cases/`, and compares the output with `tests/sols/`. For each case the driver prints whether the schedule is conflict serializable, then the 2PL result and history, then the strict 2PL result and history.
