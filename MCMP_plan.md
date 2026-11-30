# MCMP / MPMC blocking queue for the `rb` module — implementation plan

Status: implemented on branch `rb/implement-mcmp`; kept as a design
reference. No source files are modified by keeping this document.

Scope: implement the `rb` todo item

```text
- [ ] MPMC blocking push/pop with condition variables
      (the atomic build is currently SPSC lock-free)
```

together with the related lock-helper item

```text
- [ ] optional `rb_lock` / `rb_unlock` helpers to guard the
      quiescent-only structural mutations (`rb_resize`, `rb_shrink*`,
      `rb_grow_in_place`) in atomic builds
```

and the rb multi-threaded test/coverage plumbing.

---

## 1. Locked decisions

1. Use **Option B**: `t_cm_rb` owns the mutex and condition variables through
   a `t_cm_rb_sync` pointer (keeps the by-value getters copy-safe).
2. Rename `C_MINI__RB_ATOMIC` to `C_MINI__RB_THREADED`.
   - Do **not** keep `C_MINI__RB_ATOMIC`.
   - The new macro is **opt-in** (not defined by default).
3. `_timed` variants are in scope.
4. Timeout reporting stays `bool` (the current module style). No `errno`, no status enum.
5. `rb_lock` / `rb_unlock` are exposed in both builds:
   - real pthread lock/unlock in the threaded build;
   - harmless no-ops in the non-threaded build so calling code compiles both ways.
6. Bulk blocking push/pop is a later iteration. Phase 1 is scalar
   `rb_push_block` / `rb_pop_block` (+ `_timed`).
7. `MT_MODULES ?= rb` for now. `sptr` is added later when its MT tests exist.
8. Tests are split by directory:
   - `tests/<module>_tests/default/*.c`: normal build;
   - `tests/<module>_tests/mt/*.c`: threaded build.
   - Keep using `find` in the Makefile; do **not** replace it with `wildcard`.
9. Tick these `todo.md` items when the work lands:
   - `Coverage > multi-threaded tests > rb`
   - `Coverage > restrict MT tests to specific modules`
   - `Coverage > add MT tests to coverage mapping`
   - `rb > features > MPMC blocking push/pop ...`
   - `rb > features > optional rb_lock / rb_unlock ...`
   - optionally `Documentation > polish current module docs > rb`
   - leave the parent `multi-threaded tests` marker as `[:]` until `sptr` is done.

---

## 2. Build / threading model

### Non-threaded build (default, `C_MINI__RB_THREADED` not defined)

- No `<pthread.h>`, no atomics.
- `count`, `i_pos`, `o_pos` remain plain `size_t`.
- No blocking API.
- `rb_lock` / `rb_unlock` are no-op functions.
- Existing single-threaded behavior is preserved.

### Threaded build (`-DC_MINI__RB_THREADED`)

- `count`, `i_pos`, `o_pos` become `atomic_size_t`.
- `t_cm_rb` gains a pointer to a sync block:

```c
typedef struct s_cm_rb_sync {
    pthread_mutex_t lock;
    pthread_cond_t  not_empty;
    pthread_cond_t  not_full;
} t_cm_rb_sync;

/* in t_cm_rb */
t_cm_rb_sync *sync;
```

The pointer keeps `t_cm_rb` safe to copy by value, which the existing getters
and tests rely on. `rbi_sync_init` allocates it and `rbi_sync_destroy` frees it.

- Requires `-pthread` at compile and link time.
- All mutating queue operations take the mutex.
- Blocking push/pop wait on the condition variables.
- `rb_lock` / `rb_unlock` expose the mutex for user-protected structural
  mutations and compound operations.

The old “always atomic SPSC” default goes away. The README and header
documentation must call this out as a deliberate breaking change.

---

## 3. Thread-safety contract (threaded build)

### Locked internally; safe concurrently

- `rb_push`, `rb_npush`, `rb_push_safe`, `rb_npush_safe`
- `rb_pop`, `rb_npop`
- `rb_drop`, `rb_clr`
- `rb_push_block`, `rb_push_block_timed`
- `rb_pop_block`, `rb_pop_block_timed`

### Atomic/read-only; safe

- `rb_size`, `rb_empty`, `rb_full`, `rb_remaining_space`
- `rb_capacity`, `rb_is_magic`, `rb_is_valid`

### Quiescent-only, or caller must hold `rb_lock`

- Direct pointer access:
  `rb_at`, `rb_nat`, `rb_front`, `rb_back`, `rb_peek`, `rb_npeek`,
  `rb_peek_back`.
- Iteration and callback algorithms:
  `rb_iter*`, `rb_apply*`, `rb_fold*`, `rb_reduce*`, `rb_map*`, `rb_filter`,
  predicates.
- Snapshot/duplication:
  `rb_to_array`, `rb_to_loc_array`, `rb_dup`.
- Structural mutations:
  `rb_grow`, `rb_grow_in_place`, `rb_resize`, `rb_shrink`, `rb_shrink_min`.
- Destruction:
  `rb_destroy`, `rb_free` (must be quiescent; never under `rb_lock`).

`rb_lock` / `rb_unlock` are **non-recursive**.

- Structural functions do **not** lock internally; wrap them:

```c
rb_lock(&rb);
rb_grow_in_place(&rb, 64);
rb_unlock(&rb);
```

- Do not call internally-locking functions (`rb_push`, `rb_pop`, `rb_clr`,
  `rb_drop`, blocking variants) while holding `rb_lock`.
- Returned pointers (`rb_at`, `rb_peek`, `rb_pop`’s return) are only valid
  while the buffer is not being mutated by another thread. After unlock they
  can dangle. Use `elem_out` variants for safe data transfer.
- Callbacks must not call locking rb functions while `rb_lock` is held.

`rb_destroy` / `rb_free` with blocked waiters is undefined behavior. A future
`rb_close` + `closed` flag could provide graceful shutdown; out of scope here.
Tests must use `_timed` waits or guaranteed progress.

---

## 4. Public API additions

```c
/* available in both builds; no-op without C_MINI__RB_THREADED */
void rb_lock(t_cm_rb *rb);
void rb_unlock(t_cm_rb *rb);

#ifdef C_MINI__RB_THREADED
bool rb_push_block(t_cm_rb *rb, const void *data);
bool rb_push_block_timed(t_cm_rb *rb, const void *data,
                         const struct timespec *abs_timeout);
bool rb_pop_block(t_cm_rb *rb, void *elem_out);
bool rb_pop_block_timed(t_cm_rb *rb, void *elem_out,
                        const struct timespec *abs_timeout);
#endif
```

### Semantics

- `rb_push_block` waits while full; it **never overwrites**. Returns `false`
  only for invalid arguments or a pthread failure.
- `rb_push_block_timed` uses an absolute `CLOCK_MONOTONIC` deadline. Returns
  `false` on timeout. If the predicate is already true it succeeds immediately,
  even with a past deadline.
- `rb_pop_block` waits while empty. It copies the element into `elem_out`
  under the lock and returns `true`. `elem_out` may be `NULL` to discard.
  It does **not** return a pointer into the ring.
- `rb_pop_block_timed` is the timed form; `false` on timeout.
- Spurious wakeups are handled with `while (predicate) wait()`.

### Phase 2 (later)

```c
bool rb_npush_block(t_cm_rb *rb, const void *data, size_t n);
bool rb_npop_block(t_cm_rb *rb, size_t n, void *elem_out);
bool rb_npush_block_timed(...);
bool rb_npop_block_timed(...);
```

Bulk semantics to decide then:

- fail if `n > capacity` (recommended: an atomic all-or-nothing bulk op);
- otherwise wait until `n` slots/elements are available, then copy.
- No clipping, no overwrite, no partial success.

---

## 5. Header changes (`rb/round_buffer.h`)

- Replace every `#ifdef C_MINI__RB_ATOMIC` with `#ifdef C_MINI__RB_THREADED`.
- Under `C_MINI__RB_THREADED`, include:

```c
#include <pthread.h>
#include <time.h>
```

- Add the sync fields to `t_cm_rb` (at the end).
- Add internal lock/signal macros next to the atomic accessors:

```c
#ifdef C_MINI__RB_THREADED
# define RBI_LOCK(rb)          pthread_mutex_lock(&(rb)->lock)
# define RBI_UNLOCK(rb)        pthread_mutex_unlock(&(rb)->lock)
# define RBI_SIGNAL_EMPTY(rb)  pthread_cond_signal(&(rb)->not_empty)
# define RBI_SIGNAL_FULL(rb)   pthread_cond_signal(&(rb)->not_full)
# define RBI_WAKE_ALL(rb)      do {                       \
        pthread_cond_broadcast(&(rb)->not_empty);         \
        pthread_cond_broadcast(&(rb)->not_full);          \
    } while (0)
#else
# define RBI_LOCK(rb)          ((void)(rb))
# define RBI_UNLOCK(rb)        ((void)(rb))
# define RBI_SIGNAL_EMPTY(rb)  ((void)(rb))
# define RBI_SIGNAL_FULL(rb)   ((void)(rb))
# define RBI_WAKE_ALL(rb)      ((void)(rb))
#endif
```

- Add Doxygen docs for the new fields and functions.
- Update the structural-mutation warnings: in a threaded build, wrap them with
  `rb_lock` / `rb_unlock` if other threads use the locked API.

---

## 6. Lifecycle and sync initialization

### `rbi_sync_init` / `rbi_sync_destroy`

New internal helpers, probably in a small `rb/rb_sync.c` (or in
`rb/rb_deletes.c`, but a dedicated file is clearer).

```c
bool rbi_sync_init(t_cm_rb *rb);
void rbi_sync_destroy(t_cm_rb *rb);
```

`rbi_sync_init`:

1. `rb->sync = NULL;`
2. `sync = malloc(sizeof(*sync));` (fail cleanly on allocation failure).
3. `pthread_mutex_init(&sync->lock, NULL)`.
4. `pthread_condattr_init(&attr)`.
5. `pthread_condattr_setclock(&attr, CLOCK_MONOTONIC)`.
6. `pthread_cond_init(&sync->not_empty, &attr)`.
7. `pthread_cond_init(&sync->not_full, &attr)`.
8. `pthread_condattr_destroy(&attr)`.
9. `rb->sync = sync;`

On any failure: destroy whatever was initialized, free the sync block, leave
`rb->sync = NULL`, return `false`.

In the non-threaded build these helpers are empty no-ops.

### Creation paths

- `rbi_create`:
  - allocate/set up storage as today;
  - call `rbi_sync_init`;
  - on failure release storage, leave fields zeroed, return `NULL`.
- `rb_create`, `rb_create_magic`, `rb_init`, `rb_init_magic`, `rb_new`,
  `rb_new_magic`: unchanged except they inherit the above.
- `rb_from_array`:
  - validate arguments first (return `NULL` unchanged on bad args);
  - require a zeroed or freshly destroyed buffer; do not destroy a live sync
    (the API already overwrites the previous storage without freeing it);
  - initialize the new sync;
  - on sync failure, zero the storage fields so the struct is safe to
    `rb_destroy`, and return `NULL`;
  - otherwise set the storage fields as today.
- `rb_grow`, `rb_dup`: create a new destination, so sync is initialized
  normally.

### Destruction

- `rb_destroy`: release storage, then `rbi_sync_destroy`.
  - `rb->sync == NULL` guards zeroed, never-initialized and double-destroyed
    structs.
- `rb_free`: unchanged; delegates to `rb_destroy`.

---

## 7. Storage adoption (`rbi_adopt_storage`)

This is the most delicate refactor. The current implementation copies the
whole struct:

```c
old = *rb;
*rb = *src;
...
rbi_release_storage(&old);
```

That is invalid once `t_cm_rb` contains a live mutex/condvars.

Rewrite it to move only the storage and position fields:

- copy `array`, `nb_max`, `sz_e`, `map_size`, `mirrored`;
- copy `count`, `i_pos`, `o_pos` through `rbi_*_set`;
- zero the source’s storage fields;
- destroy the source’s sync (`src` was created by `rb_create` /
  `rb_from_array`, so it is initialized);
- release the destination’s old storage using saved raw fields
  (`old_array`, `old_map_size`, `old_mirrored`), never a whole-struct copy;
- preserve the destination’s `sync` pointer.

Also handle `rb == NULL`, `src == NULL`, and `rb == src` defensively; the
internal test `test_cm_rb_mirror_helpers` calls it directly.

### `rb_grow_in_place`

Remove the temporary struct copy:

```c
grown = rb_grow(rb, nb_elem_added);
if (!grown) return (false);
rbi_adopt_storage(rb, grown);
free(grown);
```

`rbi_adopt_storage` now destroys `grown`’s sync, so `free(grown)` is safe.

### `rbi_shrink_to`

Already uses a stack `t_cm_rb tmp` created via `rb_create_magic` /
`rb_from_array`; the rewritten adopt destroys `tmp`’s sync. No extra work
beyond verifying the failure paths still leave the original untouched.

---

## 8. Push/pop refactor

Split each public operation into an unlocked core plus a public locked
wrapper. Keep the cores in the same files as the public functions so they can
stay `static`.

### `rb/rb_add.c`

- `static bool rbi_push_locked(t_cm_rb *rb, const void *data,
  size_t *out_count);` — old `rb_push` body.
- `static bool rbi_npush_locked(...)` — old `rb_npush` body.
- `rb_push`:
  - validate arguments **before** locking;
  - `RBI_LOCK`, call `rbi_push_locked`, `RBI_SIGNAL_EMPTY`, `RBI_UNLOCK`.
- `rb_npush`:
  - validate, lock, call `rbi_npush_locked`, `RBI_WAKE_ALL` (bulk), unlock.
- `rb_push_safe`:
  - lock, check full under the lock (fixes the current TOCTOU), call
    `rbi_push_locked`, signal, unlock.
- `rb_npush_safe`:
  - lock, check, call `rbi_npush_locked`, wake all, unlock.
- `rb_push_block` / `rb_push_block_timed`:
  - validate, require `rb->sync`;
  - lock;
  - while `count == nb_max`: `pthread_cond_wait` / `pthread_cond_timedwait`
    on `not_full`;
  - call `rbi_push_locked` (guaranteed not full, so no overwrite);
  - signal `not_empty`; unlock.

### `rb/rb_remove.c`

- `static void *rbi_pop_locked(...)` — old `rb_pop` body.
- `static void *rbi_npop_locked(...)` — old `rb_npop` body.
- `rb_pop` / `rb_npop`: lock, core, signal `not_full` (broadcast for npop),
  unlock.
- `rb_pop_block` / `rb_pop_block_timed`:
  - validate, require `rb->sync`;
  - lock;
  - while `count == 0`: wait on `not_empty`;
  - copy one element into `elem_out` (if non-NULL) under the lock;
  - advance `o_pos`, decrement `count`;
  - signal `not_full`; unlock; return `true`.

`rb_pop` still returns an internal pointer for compatibility. That is safe
only in single-threaded/quiescent use; document it. The blocking variants
copy out and never expose the slot.

### `rb/rb_deletes.c`

- `static void rbi_clr_locked(t_cm_rb *rb);`
- `static bool rbi_drop_locked(t_cm_rb *rb, size_t n);`
- `rb_clr`: lock, `rbi_clr_locked`, signal `not_full`, unlock.
- `rb_drop`: lock, `rbi_drop_locked`, signal `not_full` (broadcast),
  unlock. `rbi_drop_locked` must not call the public `rb_clr` (recursive
  lock).
- `rb_resize` must use `rbi_clr_locked` instead of `rb_clr`.

### Wake rules summary

| operation | wake |
|---|---|
| scalar push / pop | `signal` the opposite condvar |
| bulk push / npop | `broadcast` the opposite condvar |
| `rb_clr` / `rb_drop` | broadcast `not_full` |
| `rb_resize` grow | broadcast both |
| `rb_resize` shrink | broadcast `not_full` (both is fine) |
| `rb_grow_in_place` | broadcast `not_full` (capacity grew) |
| `rb_shrink*` | broadcast both (harmless; capacity shrank) |
| `rb_filter` | broadcast `not_full` |
| `rb_destroy` | no wake; quiescent only |

Structural functions do not lock internally, but they call `RBI_WAKE_ALL` after
success. When called under `rb_lock`, the broadcast happens under the lock.
When called quiescently there are no waiters.

---

## 9. `rb_lock` / `rb_unlock`

Location: `rb/rb_sync.c`.

```c
void rb_lock(t_cm_rb *rb) {
#ifdef C_MINI__RB_THREADED
    if (rb && rb->sync) pthread_mutex_lock(&rb->sync->lock);
#else
    (void)rb;
#endif
}

void rb_unlock(t_cm_rb *rb) {
#ifdef C_MINI__RB_THREADED
    if (rb && rb->sync) pthread_mutex_unlock(&rb->sync->lock);
#else
    (void)rb;
#endif
}
```

Documentation must state:

- non-recursive;
- always pair lock/unlock;
- no-op in the non-threaded build;
- no-op if the struct was never successfully initialized;
- do not call `rb_destroy` / `rb_free` while holding the lock;
- do not call internally-locking functions while holding the lock;
- use it to guard `rb_resize`, `rb_shrink`, `rb_shrink_min`,
  `rb_grow_in_place`, `rb_grow`, `rb_filter`, iteration/snapshot calls, and
  user-level compound operations.

---

## 10. Makefile / test layout / coverage

### 10.1 Test directory split

Move every current test source:

```text
tests/<module>_tests/*.c
    -> tests/<module>_tests/default/*.c
```

Keep shared headers (e.g. `tests/rb_tests/rb_tests.h`) at the test root so both
builds can include them. Add the test root to the include path:

```make
$1_TFLAGS   := $(TFLAGS) -I$(TST_DIR)/$1_tests
$1_MTFLAGS  := $(TFLAGS) $(MT_DEFS_$1) -pthread -I$(TST_DIR)/$1_tests
$1_VGFLAGS  := $(VGFLAGS) -I$(TST_DIR)/$1_tests
$1_MTVGFLAGS:= $(VGFLAGS) $(MT_DEFS_$1) -pthread -I$(TST_DIR)/$1_tests
```

Existing test files can keep `#include "rb_tests.h"`.

### 10.2 `find`, not `wildcard`

In the module template:

```make
$1_TSRC  := $$(shell find $(TST_DIR)/$1_tests/default -name '*.c' 2>/dev/null)
$1_MTSRC := $$(shell find $(TST_DIR)/$1_tests/mt -name '*.c' 2>/dev/null)
```

The `2>/dev/null` keeps `find` quiet for modules that do not have an `mt/`
directory (only `rb` does for now). If every module gets a `default/`
directory, the first `find` needs no suppression.

The MT binary compiles `default/*.c` **and** `mt/*.c`, so it runs the full
functional suite plus the blocking tests under `C_MINI__RB_THREADED`.

`test_main_rb.c` stays in `default/` and gets:

```c
#ifdef C_MINI__RB_THREADED
    test_cm_rb_block();
    test_cm_rb_block_mpmc();
    test_cm_rb_lock_helpers();
#endif
```

Declare those in `rb_tests.h` under the same macro. The default binary has no
unresolved reference because the macro is off.

### 10.3 Module activation

User variable:

```make
MT_MODULES ?= rb
```

Per-module defines:

```make
MT_DEFS_rb   := -DC_MINI__RB_THREADED
MT_DEFS_sptr := -DC_MINI__SPTR_THREADED   # later
```

Derived lists (filtered by the selected modules, so `MODULE=da` does not
build rb MT tests):

```make
override MT_TARGETS         := $(filter $(MT_MODULES),$(TARGET_MODULES))
override MT_TARGET_TESTS    := $(addprefix test_,$(addsuffix _mt.out,$(MT_TARGETS)))
override MT_TARGET_VG_TESTS := $(addprefix test_,$(addsuffix _mt.vg.out,$(MT_TARGETS)))
override MT_PRD_FILES       := $(patsubst %.out,./$(BUILD_DIR)/%.profraw,$(MT_TARGET_TESTS))
```

Only modules in `MT_MODULES` **and** with `tests/<module>_tests/mt/*.c` get an
MT binary.

### 10.4 Object trees

```text
build/rb/*.o                         default lib objects
build/tests/rb/*.o                   default test-build module objects
build/tests/rb_tests/default/*.o     default test sources
build/mt/rb/*.o                      MT module objects
build/mt/tests/rb_tests/default/*.o  MT build of the normal tests
build/mt/tests/rb_tests/mt/*.o       MT-only tests
build/vg/...                         default valgrind objects
build/vg/mt/...                      MT valgrind objects
```

Template rules, gated by
`ifneq ($$(filter $1,$$(MT_MODULES)),)` and non-empty `$1_MTSRC`:

```make
$(BUILD_DIR)/mt/$1/%.o: $1/%.c
	@mkdir -p $$(dir $$@)
	$(CC) $$($1_MTFLAGS) -c $$< -o $$@

$(BUILD_DIR)/mt/$(TST_DIR)/$1_tests/%.o: $(TST_DIR)/$1_tests/%.c
	@mkdir -p $$(dir $$@)
	$(CC) $$($1_MTFLAGS) -c $$< -o $$@

$(BUILD_DIR)/vg/mt/$1/%.o: $1/%.c
	@mkdir -p $$(dir $$@)
	$(CC) $$($1_MTVGFLAGS) -c $$< -o $$@

$(BUILD_DIR)/vg/mt/$(TST_DIR)/$1_tests/%.o: $(TST_DIR)/$1_tests/%.c
	@mkdir -p $$(dir $$@)
	$(CC) $$($1_MTVGFLAGS) -c $$< -o $$@

test_$1_mt.out: $$($1_MTOBJSRC) $$($1_MTOBJ)
	$(CC) $$($1_MTFLAGS) $$^ -o $$@ $$(TLINKER_FLAGS)

test_$1_mt.vg.out: $$($1_MTOBJSRCVG) $$($1_MTOBJVG)
	$(CC) $$($1_MTVGFLAGS) $$^ -o $$@ $$(TLINKER_FLAGS)

./$(BUILD_DIR)/test_$1_mt.profraw: test_$1_mt.out
	@LLVM_PROFILE_FILE=$$@ ./$$^ 1> /dev/null && \
		$(PRINT) "$(SUCCESS)%s ok$(TXT_RESET)\n" "$$^" || \
		$(PRINT) "$(FAIL)%s failed$(TXT_RESET)\n" "$$^";
```

Also add the MT dependency files to `D_FILES`.

### 10.5 Running tests

```make
test_module: $(TARGET_TESTS) $(MT_TARGET_TESTS)
tests_run:   $(TARGET_VG_TESTS) $(MT_TARGET_VG_TESTS)
valgrind:    $(TARGET_VG_TESTS) $(MT_TARGET_VG_TESTS)
clean:       ... $(MT_TARGET_TESTS) $(MT_TARGET_VG_TESTS)
```

The existing loop:

```make
for t in $^; do timeout $(VTIMEOUT) valgrind $(VFLAGS) -q ./$$t; done
```

then runs the MT binaries too.

CI needs no structural change: `make valgrind MODULE="$MODULES"` automatically
picks up `test_<mod>_mt.vg.out` when `<mod>` is in `MT_MODULES`. The
change-detection already maps `tests/<module>_tests/...` back to the module.

Optional CI hardening: add a threaded library build step so `CFLAGS`/`-O2`
compilation of the threaded path is also checked:

```yaml
- name: Build threaded rb module
  if: contains(needs.changes.outputs.modules, 'rb')
  run: make module MODULE=rb CM_THREADED=1
```

### 10.6 Coverage merge

Coverage is the main reason for the two-binary design.

- Add MT profraws to the merge input:

```make
PRD_FILES += $(MT_PRD_FILES)
```

- Add MT binaries to the `llvm-cov` object list:

```make
TST_PROGS += $(MT_TARGET_TESTS)
```

Then:

- `llvm-profdata merge -sparse` merges default + MT profiles;
- `llvm-cov show ... -object=$(TST_PROGS)` unions coverage from both binaries;
- `#ifdef C_MINI__RB_THREADED` branches covered only by the MT binary appear
  as covered;
- the non-threaded branches from the default binary remain covered;
- `tests/` sources stay excluded by the existing
  `-ignore-filename-regex='$(TST_DIR)/*'`.

`$(COV_DIR)/index.html` already depends on `$(PRD_TARGET)`, so no extra rule
is needed.

### 10.7 Library build gate

Add a generic user knob:

```make
CM_THREADED ?= 0
override CM_THREADED_DEFS := $(if $(filter 1,$(CM_THREADED)),$(foreach m,$(TARGET_MODULES),$(MT_DEFS_$(m))),)
ifeq ($(CM_THREADED),1)
    CFLAGS += -pthread $(CM_THREADED_DEFS)
endif
```

Usage:

```sh
make module MODULE=rb                 # single-threaded lib
make module MODULE=rb CM_THREADED=1   # threaded lib
```

`CM_THREADED=1` applies each selected module's `MT_DEFS_<module>` define, so
new threaded modules only need to add their entry to the mapping. The threaded
library and any example using the blocking API must be built with the same
macro and `-pthread`, otherwise `t_cm_rb`’s layout differs.

Examples: pass `-pthread` and `$(CM_THREADED_DEFS)` when `CM_THREADED=1`.

---

## 11. Tests

### 11.1 New MT suite: `tests/rb_tests/mt/test_block.c`

- Lifecycle:
  - create/destroy;
  - double destroy;
  - destroy on a zeroed struct;
  - invalid arguments to every blocking function.
- Init failure injection:
  - `pthread_cond_init_set_call_limit(0)` and `(1)`;
  - `pthread_mutex_init` wrapper (new) to cover the mutex-failure branch;
  - verify `rb_create` / `rb_from_array` fail cleanly and leak nothing.
- `rb_from_array` sync-init failure leaves the caller array untouched and the
  buffer safe to destroy.
- Basic blocking push/pop with a non-full/non-empty buffer (no wait).
- Full buffer: producer blocks until a consumer pops.
- Empty buffer: consumer blocks until a producer pushes.
- `_timed` timeout on full/empty.
- `_timed` success when space/data arrives.
- MPMC stress:
  - e.g. 4 producers × 200 items, 4 consumers;
  - unique payload per item;
  - consumers pop an exact total count (no shutdown flag needed);
  - assert every value is seen exactly once;
  - keep iteration counts modest so valgrind stays fast.
- `rb_clr` wakes blocked producers.
- `rb_drop` wakes blocked producers.
- `rb_lock` + `rb_grow_in_place` wakes blocked producers.
- `rb_lock` + `rb_resize` grow wakes blocked consumers.
- `rb_lock` / `rb_unlock` no-op test in the default suite.

### 11.2 Existing test audit

With `C_MINI__RB_THREADED` on, the MT binary compiles the whole default suite.
By-value `t_cm_rb` copies (`bad = rb;` etc.) copy the shared `sync` pointer, so
they are safe for read-only use. Never call `rb_destroy` on a copy.

- `test_add.c` copies then calls `rb_push`/`rb_npush`; validation rejects the
  invalid copies before locking.
- Stack-array `rb_from_array` tests that never destroy leak the sync block:
  clear `rb.array` before `rb_destroy` so the caller-owned array is not freed
  and the sync block is released. Fixed in `test_init.c`, `test_remove.c` and
  `test_magic.c`.
- Double-destroy and failed-create paths are valgrind-clean.

### 11.3 New test harness wrapper

Add `pthread_mutex_init` to the fault-injection harness:

- `common_base/tests.h`: counter, limit, `__wrap_pthread_mutex_init`,
  setter.
- `Makefile` `TLINKER_FLAGS`: `-Wl,--wrap=pthread_mutex_init`.
- Use it in the MT init-failure tests.

Optionally also wrap `pthread_condattr_init` / `pthread_condattr_setclock` if
their failure branches are checked and coverage requires it.

---

## 12. Documentation / examples / todo

- `rb/round_buffer.h`:
  - document `C_MINI__RB_THREADED`;
  - document the new fields;
  - document `rb_lock` / `rb_unlock`;
  - document blocking/timed push/pop;
  - update structural-mutation warnings for the threaded build.
- `README.md`:
  - replace “optional stdatomic build for lock-free SPSC” with the new
    opt-in threaded MPMC build;
  - mention `-pthread`, blocking push/pop, timed variants, and the
    quiescent-only / `rb_lock` rules;
  - mention the MT test split and `MT_MODULES`.
- `todo.md`: tick the items listed in section 1.
- Optional `examples/rb/blocking.c` producer/consumer demo. Build with:

```sh
make examples MODULE=rb CM_THREADED=1
```

---

## 13. Risks and edge cases

1. **Struct copies**: the sync block is behind a pointer, so by-value copies of
   `t_cm_rb` are safe for read-only use and share the same mutex. Never
   `rb_destroy` a copy: ownership of the sync block and storage stays with the
   original.
2. **Adoption path**: `rbi_adopt_storage` must preserve the destination’s sync
   pointer and destroy the temp’s sync. Do not `*rb = *src`.
3. **Failed sync init**: leave `rb->sync = NULL` before any failure return, so
   `rb_destroy` is safe. Zero the storage fields if `rb_from_array` fails.
4. **Recursive locking**: structural functions do not lock; public
   push/pop/clr/drop do. `rb_drop`/`rb_resize` must use unlocked helpers.
5. **Lost wakeups**: every operation that frees space must signal `not_full`;
   every operation that adds data must signal `not_empty`. Bulk/structural
   ops broadcast.
6. **Timed wait clock**: use `pthread_condattr_setclock(CLOCK_MONOTONIC)`;
   document that `abs_timeout` is monotonic. Tests must not enable the fake
   clock for timed waits.
7. **Destroy with waiters**: undefined. Document; use `_timed` in tests.
8. **Non-threaded no-op locks**: `rb_lock`/`rb_unlock` no-op so user code
   compiles in both builds.
9. **Macro rename**: `C_MINI__RB_ATOMIC` disappears. Update every reference
   (`rb/round_buffer.h`, `rb/rb_mirror.c`, README, todo, any downstream user).
10. **`rb_pop` pointer**: still returns an internal pointer. In the threaded
    build it is only safe while no other thread mutates after unlock. Prefer
    `elem_out` / `rb_pop_block`.
11. **Amalgamated single header**: `make single_file MODULE=rb` includes the
    new source. Threaded code stays behind `C_MINI__RB_THREADED`; users
    defining it must compile with `-pthread`.
12. **Coverage merge**: both binaries must appear in `PRD_FILES` and
    `TST_PROGS`; otherwise the `#ifdef` branches are missing from the report.

---

## 14. Implementation order

1. Rename `C_MINI__RB_ATOMIC` to `C_MINI__RB_THREADED`; add sync fields and
   lifecycle; add `rb_lock`/`rb_unlock`; split push/pop/clr/drop into unlocked
   cores + locked wrappers.
2. Rewrite `rbi_adopt_storage` and `rb_grow_in_place`; verify grow/shrink/
   resize in both builds.
3. Add blocking and timed push/pop; add wake rules to clr/drop/resize/grow/
   filter.
4. Move tests to `default/` / `mt/`; add the Makefile MT plumbing and
   coverage merge.
5. Add the MT tests and the fault-injection wrapper.
6. Docs, README, todo, optional example.
7. Phase 2: bulk `rb_npush_block` / `rb_npop_block` (+ timed).

---

## 15. Verification

```sh
make module MODULE=rb
make module MODULE=rb CM_THREADED=1
make test_module MODULE=rb
make valgrind MODULE=rb
make coverage MODULE=rb
make norm_check FILES="rb/round_buffer.h rb/*.c tests/rb_tests/mt/*.c Makefile"
make doxygen_check MODULE=rb
make single_file MODULE=rb
make examples MODULE=rb CM_THREADED=1
```

Optional:

```sh
make tsan MODULE=rb   # new target: MT test binary with -fsanitize=thread
```

---

## 16. Assumptions

- The `tests/<module>_tests/default/` split is applied repo-wide (mechanical
  move) so the template’s `find` works uniformly. If only `rb` should be
  split now, add a temporary fallback that finds `tests/<module>_tests/*.c`
  minus `mt/` for modules without a `default/` directory.
- Shared test headers stay at `tests/<module>_tests/` and the test root is
  added to the include path.
- `MT_MODULES` defaults to `rb`; `sptr` is added when its MT tests are
  written.
- No `rb_close`/shutdown flag in this iteration.
- Bulk blocking push/pop is a follow-up, not part of the first green build.
