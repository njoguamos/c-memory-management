# Refactor Guide: One Independent Program Per Folder (Beginner Step-by-Step)

This guide shows you how to organize nested folders so each folder is its own
independent C program with its own `main()` — without CMake `duplicate main` errors.

You will do everything yourself. No automatic script.

---

## 0. What is the problem?

In CMake:

```cmake
add_executable(my_program main1.c main2.c)
```

means: "link all these `.c` files into **one** program."

A C program can only have **one** `main()` function.

So if you do this:

```cmake
add_executable(c_memory_management
  structs/intro/main.c
  structs/pointers/main.c
)
```

you get an error like:

```text
duplicate symbol '_main'
multiple definition of `main`
```

because two different `main()` functions are forced into one binary.

**Solution:** one `add_executable()` per folder. Each folder = one binary = one `main()` is allowed.

Your current file `CMakeLists.txt` has the problem:

```cmake
add_executable(c_memory_management
        structs/intro/main.c)
```

As soon as you add a second exercise, it breaks.

---

## 1. Final structure we want

```text
.
├── CMakeLists.txt              # root: you edit once, then never again
├── munit/
│   ├── CMakeLists.txt          # NEW file you create
│   ├── munit.c
│   └── munit.h
└── structs/
    ├── intro/                  # existing exercise
    │   ├── CMakeLists.txt      # NEW file you create
    │   ├── coord.h
    │   └── main.c              # its own main() - OK
    ├── hello/                  # moved from ./main.c
    │   ├── CMakeLists.txt      # NEW file you create
    │   └── main.c
    ├── demo_test/              # moved from ./main_test.c
    │   ├── CMakeLists.txt      # NEW file you create
    │   └── main.c
    └── pointers/               # example future exercise
        ├── CMakeLists.txt      # you copy-paste for each new topic
        └── main.c
```

Rules:

1. Every folder under `structs/` that is a program must have its own `CMakeLists.txt`.
2. Target names must be unique. Use folder path with `_`: `structs_intro`, `structs_pointers`.
3. Root `CMakeLists.txt` auto-finds new folders, so you do not edit it again.

---

## 2. Step 1 — Make `munit` a reusable library

### 2.1 What is this?

Right now every exercise would need to compile `munit.c` by itself.
Instead we build `munit` once as a static library (`libmunit.a`) and link it.

### 2.2 What to do

Create a new file: `munit/CMakeLists.txt`

Put exactly this inside:

```cmake
add_library(munit STATIC munit.c)
target_include_directories(munit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
```

Explanation for beginners:

* `add_library(munit STATIC munit.c)` = "build munit.c once as a library called munit".
* `target_include_directories(... PUBLIC ...)` = "any program that uses munit automatically knows where `munit.h` is".
* Do NOT add `munit/example.c` here. That file has its own `main()`, it would break the library.

---

## 3. Step 2 — Give `structs/intro` its own CMake file

### 3.1 What to do

Create a new file: `structs/intro/CMakeLists.txt`

Put this inside:

```cmake
add_executable(structs_intro main.c)
target_link_libraries(structs_intro PRIVATE munit)
add_test(NAME structs_intro COMMAND structs_intro)
```

Explanation:

* `add_executable(structs_intro main.c)` = "make a program called structs_intro from only this folder's main.c".
* `target_link_libraries(... PRIVATE munit)` = "let this program use the munit library from Step 1".
* Only list this folder's files. Never add another folder's `main.c` here.

This file is your template. You will copy it for every new exercise.

### 3.2 Fix the include in `structs/intro/main.c`

Open `structs/intro/main.c`.

Change this line:

```c
#include "../munit/munit.h"
```

to:

```c
#include "munit.h"
```

Why? Because Step 1 already tells CMake where `munit.h` lives. You no longer need the `../` hack.

---

## 4. Step 3 — Rewrite the root `CMakeLists.txt` once

### 4.1 Open root `CMakeLists.txt`

Replace the entire content with this:

```cmake
cmake_minimum_required(VERSION 3.20)
project(c_memory_management C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(CTest)
enable_testing()

add_subdirectory(munit)

# Auto-find every exercise folder (any depth) that has a CMakeLists.txt.
# Works for structs/intro, pointers/basics, my-new-group/topic, etc.
# No edits needed when you add new groups — just add the folder + its CMakeLists.txt.
file(GLOB_RECURSE EXERCISE_CMAKES CONFIGURE_DEPENDS
  RELATIVE ${CMAKE_SOURCE_DIR} "*/CMakeLists.txt")
if(EXERCISE_CMAKES)
  list(SORT EXERCISE_CMAKES)
endif()
foreach(cmake_file IN LISTS EXERCISE_CMAKES)
  get_filename_component(exercise_dir "${cmake_file}" DIRECTORY)
  # Skip shared lib (already added above) and build/output dirs
  if(exercise_dir STREQUAL "munit"
     OR exercise_dir STREQUAL "build"
     OR exercise_dir MATCHES "^build/"
     OR exercise_dir MATCHES "^cmake-build"
     OR exercise_dir MATCHES "^\\.git")
    continue()
  endif()
  add_subdirectory(${exercise_dir})
endforeach()
```

What each part means:

* `cmake_minimum_required(VERSION 3.20)` — old `4.3` is too new, most computers do not have it. `3.20` works everywhere.
* `add_subdirectory(munit)` — build the library from Step 1.
* `file(GLOB_RECURSE ... "*/CMakeLists.txt")` — find every `CMakeLists.txt` in any subfolder, e.g. `structs/intro`, `pointers/basics`, `my-group/topic`.
* `foreach + add_subdirectory` — load each exercise that has its own `CMakeLists.txt`.
* `CONFIGURE_DEPENDS` — CMake re-scans when you add a new folder, no manual re-run tricks needed.
* The `if(exercise_dir ...)` block skips `munit/` (already added) and `build/` output so they are not added twice.
* After this, you never edit root again when adding new exercises or new groups.

Delete these old lines, do not keep them:

```cmake
include_directories(structs)
include_directories(munit)
add_executable(c_memory_management ...)
```

Why delete? `include_directories` is global and old-style. We now use per-target `target_include_directories` / `target_link_libraries`, which is safer.

---

## 5. Step 4 — Move loose `main.c` files out of root

You currently have:

```text
./main.c
./main_test.c
./structs/intro/main.c
```

The two files at root have no folder, so they cannot get their own target. Every `main()` must live in its own folder.

### 5.1 Run in terminal from project root:

```bash
mkdir -p structs/hello structs/demo_test
mv main.c structs/hello/main.c
mv main_test.c structs/demo_test/main.c
```

Check with `ls`:

```bash
ls structs/hello/
ls structs/demo_test/
ls structs/intro/
```

You should see a `main.c` in each.

### 5.2 Create `structs/hello/CMakeLists.txt`:

```cmake
add_executable(structs_hello main.c)
add_test(NAME structs_hello COMMAND structs_hello)
```

No `munit` link needed because hello world does not use munit.

### 5.3 Create `structs/demo_test/CMakeLists.txt`:

```cmake
add_executable(structs_demo_test main.c)
target_link_libraries(structs_demo_test PRIVATE munit)
add_test(NAME structs_demo_test COMMAND structs_demo_test)
```

---

## 6. Step 5 — Clean old build and build new way

Your folder `cmake-build-debug/` still remembers the old single-program setup. Delete the cache.

From project root, run:

```bash
rm -rf build cmake-build-debug
cmake -S . -B build
cmake --build build
```

What you should see:

```text
build/munit/libmunit.a
build/structs/intro/structs_intro
build/structs/hello/structs_hello
build/structs/demo_test/structs_demo_test
```

Separate binaries = success. No `duplicate main` error.

Run one to test:

```bash
./build/structs/intro/structs_intro
./build/structs/hello/structs_hello
```

If you use CLion:

1. `File > Reload CMake Project`
2. Look at Run Configuration dropdown — you will now see `structs_intro`, `structs_hello`, etc. as separate choices.

---

## 7. Step 6 — How to add a new nested program (do this forever)

Example: you want `structs/pointers/`.

1. Create folder:

```bash
mkdir -p structs/pointers
```

2. Create `structs/pointers/main.c` with any `main()` you want:

```c
#include <stdio.h>

int main() {
    printf("pointers exercise\n");
    return 0;
}
```

3. Create `structs/pointers/CMakeLists.txt` (copy from intro):

```cmake
add_executable(structs_pointers main.c)
target_link_libraries(structs_pointers PRIVATE munit)
add_test(NAME structs_pointers COMMAND structs_pointers)
```

If your new exercise does NOT use munit, omit the second line.

4. Build — no root edit needed:

```bash
cmake -S . -B build
cmake --build build
./build/structs/pointers/structs_pointers
```

New binary appears automatically. That is the auto-discover part.

---

## 8. Common beginner mistakes

1. **Adding two `main.c` to one `add_executable`.**
   Wrong:
   ```cmake
   add_executable(foo main.c ../other/main.c)
   ```
   Right: one folder, one `add_executable`, only its own files.

2. **Same target name twice.**
   Wrong: two folders both use `add_executable(my_prog ...)`.
   Right: `structs_intro` vs `structs_pointers`.

3. **Forgetting `CMakeLists.txt` in new folder.**
   Root only loads folders that contain `CMakeLists.txt`. No file = folder ignored, no error, just no binary. Confusing, so always create it.

4. **Editing `build/` files.**
   Never edit anything inside `build/`. Only edit source `CMakeLists.txt`, then rebuild.

5. **Keeping `munit/example.c` in library.**
   Only `munit.c` goes in `add_library`. `example.c` has a `main()` and will cause duplicate main again.

---

## 9. Checklist

- [ ] `munit/CMakeLists.txt` created
- [ ] `structs/intro/CMakeLists.txt` created, include fixed to `#include "munit.h"`
- [ ] Root `CMakeLists.txt` replaced with auto-discover version
- [ ] `main.c` -> `structs/hello/main.c` + its `CMakeLists.txt`
- [ ] `main_test.c` -> `structs/demo_test/main.c` + its `CMakeLists.txt`
- [ ] `rm -rf build cmake-build-debug && cmake -S . -B build && cmake --build build` succeeds
- [ ] Tested adding `structs/pointers/` without touching root

---

## 10. Adding new groups (not just `structs/`) and deeper nesting

Root now uses `file(GLOB_RECURSE ... "*/CMakeLists.txt")`, so any depth and any
top-level group works: `structs/intro`, `pointers/basics`, `memory/heap/arena/`, etc.

Rules for a new exercise to be auto-found + tested in CI:

1. Create folder + `main.c` with its own `main()`.
2. Create `CMakeLists.txt` inside it, e.g. for `pointers/demo`:
   ```cmake
   add_executable(pointers_demo main.c)
   target_link_libraries(pointers_demo PRIVATE munit) # only if it uses munit
   add_test(NAME pointers_demo COMMAND pointers_demo)
   ```
3. Target name must be globally unique (`pointers_demo`, not `demo`).
4. Rebuild — no root edit needed:
   ```bash
   cmake -S . -B build
   cmake --build build
   ctest --test-dir build --output-on-failure
   ```
