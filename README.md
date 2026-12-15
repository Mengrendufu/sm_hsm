# sm_hsm

Lightweight hierarchical state machine (HSM) infrastructure for C, aimed at embedded targets and simple host-side validation.

The optional low-level tracer lives in the standalone [`sm_tracer_lib`](https://github.com/Mengrendufu/sm_tracer_lib) repository. The example under `examples/` enables semantic trace and maps the optional HSM trace hooks to `sm_semtrace`.

## Highlights

- **UML-style hierarchical states** with super-state fallback
- **Entry / exit / initial transitions** built into the core dispatch flow
- **Portable embedded design** via a small platform adaptation layer
- **Host-side example** under `examples/` that demonstrates a nested statechart and can be compiled on a desktop toolchain

## Repository layout

```text
sm_hsm/
├── include/
│   └── sm_hsm.h      # Core hierarchical state machine API
├── src/
│   └── sm_hsm.c      # HSM engine implementation
├── examples/
│   ├── application/
│   │   ├── main.c
│   │   ├── smhsmtst.c
│   │   └── smhsmtst.h
│   ├── bsp/
│   │   ├── bsp.c
│   │   └── bsp.h
│   ├── ports/
│   │   ├── dbc_assert.h
│   │   ├── sm_port.c
│   │   ├── sm_port.h
│   │   └── smhsmtst_port.h
│   └── run.sh

├── LICENSE
└── README.md
```

## What is included

### 1. `SM_Hsm`: hierarchical state machine core

The core engine in `include/sm_hsm.h` and `src/sm_hsm.c` provides:

- a compact `SM_Hsm` runtime object with `curr` and `next` state pointers
- explicit state descriptors (`SM_HsmState`) containing:
  - `super`
  - `init_`
  - `entry_`
  - `exit_`
  - `handler_`
- initialization, dispatch, and transition support through:
  - `SM_Hsm_init_()`
  - `SM_Hsm_dispatch_()`
  - `SM_Hsm_transition_()`

State handlers return one of three outcomes:

- `SM_RET_HANDLED`
- `SM_RET_TRAN`
- `SM_RET_SUPER`

This lets a child state handle an event, request a transition, or delegate processing to its parent state.

### 2. Design-by-contract hooks

The library sources use `SM_REQUIRE(...)`, `SM_ENSURE(...)`, `SM_ASSERT(...)`,
`SM_ALLEGE(...)`, `SM_ERROR(...)`, and `SM_DEFINE_MODULE(...)`, but the
repository does not ship a contract implementation. `sm_port.h` supplies those
macros.

The host port in `examples/ports/sm_port.h` includes the QuantumLeaps
[`dbc_assert.h`](https://github.com/QuantumLeaps/DBC-for-embedded-C) and maps
the `SM_*` macros onto `DBC_*`. `examples/bsp/bsp.c` implements
`DBC_fault_handler()`.

## Quick start

There is no build system in this repository yet, so integration is intentionally simple: add the source files to your own project and provide a platform port header.

### Minimal integration steps

1. Add `include/` to your compiler include path.
2. Compile `src/sm_hsm.c`.
3. Provide a `sm_port.h` visible to the library sources.
4. Provide the `SM_*` contract macros through `sm_port.h`; the host example maps them to `dbc_assert.h`.

## Host-side validation notes

The repository already contains a desktop-friendly port in `examples/ports/sm_port.h` and a sample nested state machine in `examples/application/smhsmtst.c`.

The following object builds were verified on a GCC-like toolchain:

```bash
gcc -std=c99 -Wall -Wextra -pthread -Iinclude -Iexamples/application -Iexamples/bsp -Iexamples/ports -I../sm_semtrace/include -I../sm_semtrace/sm_hdlc/include -c src/sm_hsm.c
gcc -std=c99 -Wall -Wextra -Iinclude -Iexamples/application -Iexamples/bsp -Iexamples/ports -I../sm_semtrace/include -I../sm_semtrace/sm_hdlc/include -c examples/application/smhsmtst.c
```

### Semantic trace demo

The example enables `SM_HSM_TRACE_ENABLE` and `SM_SEMTRACE_ENABLE`. It runs `SmHsmTst_test()` and a `SM_SemTrace_idle()` pump thread concurrently, using a pthread mutex for the trace runtime critical sections. The BSP delivers each completed HDLC frame as one UDP datagram to `127.0.0.1:55000`; `run.sh` starts a local receiver and writes the reassembled stream to `sm_trace.bin`:

```bash
./examples/run.sh
```

The script builds the example, runs the UDP receiver and demo, prints a decoded summary of the trace frames, and leaves the raw stream in `examples/sm_trace.bin`.

`examples/bsp/bsp.c` is still useful as a reference BSP stub: it implements `DBC_fault_handler()` for the host port. `examples/ports/dbc_assert.h` is vendored from QuantumLeaps DBC-for-embedded-C (MIT).

## Example statechart in `examples/`

`examples/application/smhsmtst.c` demonstrates a multi-level hierarchical state machine with states such as:

- `s`
- `s1`
- `s11`
- `s2`
- `s21`
- `s211`

The example shows how to:

- define state descriptors statically
- wire up parent-child relationships
- provide entry, exit, and init handlers
- translate external signals into HSM dispatch calls
- keep user data in the containing active object and access it through `container_of(...)`

It is a good starting point if you want to port the library into an MCU project and need a concrete pattern for organizing states.

### Abstract `SM_Hsm` snapshot

If you strip away the test-specific names and keep only the reusable structure, the sample can be read in three complementary ways.

#### 1. Annotated ASCII snapshot

```text
Class
└── state Parent
    ├── state BranchA          # child of Parent
    │   └── state LeafA        # default leaf entered by Parent init
    └── state BranchB          # sibling of BranchA
        └── state MidB         # nested composite state
            └── state LeafB    # default leaf entered by BranchB / MidB path

Top initial  -> BranchB
Parent init  -> LeafA
BranchA init -> LeafA
BranchB init -> LeafB
MidB init    -> LeafB
```

#### 2. Mermaid state diagram

```mermaid
stateDiagram-v2
    [*] --> BranchB : Top initial

    state Parent {
        [*] --> LeafA : Parent init

        state BranchA {
            [*] --> LeafA : BranchA init
        }

        state BranchB {
            [*] --> LeafB : BranchB init

            state MidB {
                [*] --> LeafB : MidB init
            }
        }
    }
```

#### 3. Abstract-to-test mapping

| Abstract role | Meaning in the pattern | Concrete symbol in `examples/application/smhsmtst.c` |
|---|---|---|
| `Class` | containing object that owns `SM_Hsm` and user data | `SmHsmTst` |
| `Parent` | top-level composite state | `SmHsmTst_s` |
| `BranchA` | first child branch under `Parent` | `SmHsmTst_s1` |
| `LeafA` | default leaf for the `Parent` / `BranchA` side | `SmHsmTst_s11` |
| `BranchB` | second child branch under `Parent` | `SmHsmTst_s2` |
| `MidB` | nested composite under `BranchB` | `SmHsmTst_s21` |
| `LeafB` | default leaf for the `BranchB` / `MidB` side | `SmHsmTst_s211` |
| `Top initial -> BranchB` | initial transition issued by the top initializer | `SmHsmTst_TOP_initial_() -> SmHsmTst_s2` |

#### 4. Abstract state declaration snippet

The test file also shows a repeatable declaration pattern for composite states and leaf states. Abstracted into a reusable snippet, it looks like this:

```c
// Top initial
static SM_StatePtr Class_TOP_initial_(SM_Hsm * const me) SM_HSM_RETT;

// Composite state: has init, entry, exit, handler
static SM_StatePtr Class_Parent_init_(SM_Hsm * const me) SM_HSM_RETT;
static void Class_Parent_entry_(SM_Hsm * const me) SM_HSM_RETT;
static void Class_Parent_exit_(SM_Hsm * const me) SM_HSM_RETT;
static SM_RetState Class_Parent_(SM_Hsm * const me,
                                 Event const * const e) SM_HSM_RETT;

SM_HsmState SM_HSM_ROM Class_Parent = {
    (SM_StatePtr)NULL,
    (SM_InitHandler)&Class_Parent_init_,
    (SM_ActionHandler)&Class_Parent_entry_,
    (SM_ActionHandler)&Class_Parent_exit_,
    (SM_StateHandler)&Class_Parent_
};

// Leaf state: no init handler
static void Class_Leaf_entry_(SM_Hsm * const me) SM_HSM_RETT;
static void Class_Leaf_exit_(SM_Hsm * const me) SM_HSM_RETT;
static SM_RetState Class_Leaf_(SM_Hsm * const me,
                               Event const * const e) SM_HSM_RETT;

SM_HsmState SM_HSM_ROM Class_Leaf = {
    (SM_StatePtr)&Class_Parent,
    (SM_InitHandler)NULL,
    (SM_ActionHandler)&Class_Leaf_entry_,
    (SM_ActionHandler)&Class_Leaf_exit_,
    (SM_StateHandler)&Class_Leaf_
};
```

The naming can vary, but the structural pattern stays the same: **prototype block first, then one `SM_HsmState` descriptor per state, with `super` linking the hierarchy and `init_` set to `NULL` for leaves**.

This is the useful pattern to copy into your own project:

- a containing **Class** owns one `SM_Hsm` member plus any user data
- each **state** is declared as an `SM_HsmState` descriptor
- composite states may define `init_` to select their default child
- leaf states omit `init_`
- event handlers may handle locally, bubble to `super`, or request a transition

So although the `examples/` demo uses concrete names, the reusable model is really just: **one owner object + a tree of parent/child states + initial transitions that enter the default leaf**.

## Porting guide

This repository is designed to be portable rather than tied to one BSP or toolchain.

### Required adaptation point: `sm_port.h`

The library sources include `sm_port.h`. The sample implementation lives at `examples/ports/sm_port.h`, but embedded projects should provide their own version.

At minimum, your port usually needs:

- `<stdbool.h>`
- `<stddef.h>`
- the `SM_*` contract macros (`SM_REQUIRE`, `SM_ENSURE`, `SM_ERROR`, `SM_DEFINE_MODULE`, ...)
- a `container_of(...)` macro

### HSM-related configuration macros

`sm_hsm.h` is intentionally configurable through macros:

| Macro | Purpose | Typical host / Cortex-M | Typical 8051 / C51 |
|---|---|---|---|
| `SM_HSM_ROM` | state table storage qualifier | `const` | `const code` |
| `SM_HSM_RETT` | function reentrancy / calling qualifier | empty | `reentrant` |
| `SM_MAX_NEST_DEPTH_` | maximum supported nesting depth | default `5` or project-specific | project-specific |

The header itself explicitly calls out 8051 and Cortex-M style usage, so porting between small MCUs was part of the intended design.

### Contract macros

`sm_port.h` must define the contract macros used by the core:

```c
SM_REQUIRE(cond_);
SM_ENSURE(cond_);
SM_ERROR(label_);
SM_DEFINE_MODULE(name_);
```

The host port maps them onto the vendored `dbc_assert.h`; any contract layer
works as long as a failing check reaches a handler that does not return.

### Porting checklist

When moving this repo into a new board support package or MCU family, verify the following:

- [ ] `sm_port.h` is supplied by the target project
- [ ] `SM_HSM_ROM` matches the target compiler memory model
- [ ] `SM_HSM_RETT` matches any required calling or reentrant qualifiers
- [ ] `container_of(...)` works correctly for your compiler
- [ ] the `SM_*` contract macros are defined by `sm_port.h`
- [ ] `SM_MAX_NEST_DEPTH_` is large enough for your deepest state hierarchy

## Design notes

- The HSM core is table-driven through state descriptors rather than switch-only flat state handlers.
- The transition algorithm computes exit and entry paths and handles least-common-ancestor behavior for nested states.
- The sample port in `examples/` is intentionally small and readable, making it a useful template for new platforms.

## Limitations of the current repository

- No `Makefile`, `CMakeLists.txt`, or CI workflow is included yet.
- No packaged release or install target is defined.

## License

This project is licensed under **WTFPL v2**. See [`LICENSE`](./LICENSE).
