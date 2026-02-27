
## Build / configuration (CLion + CMake)

This project is a minimal CMake/C++20 executable (`ping`) intended to run on **macOS**. It currently creates a raw ICMP socket, so **running requires root**.

CLion workspace (provided):

- CMake profile: `Debug`
- Build dir: `cmake-build-debug/`
- Target: `ping`

### Configure + build (verified)

From the repository root:

```bash
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug --target ping
```

The resulting binary is `cmake-build-debug/ping`.

### Run

Raw sockets require elevated privileges on macOS:

```bash
sudo ./cmake-build-debug/ping
```

Expected output (current implementation):

```text
Raw socket created!
```

If you run without `sudo`, socket creation should fail and `perror("socket")` will print something like `Operation not permitted`.

## Testing

There are currently no permanent tests committed to the repository. The project is small enough that it’s reasonable to add tests using **CTest** (built into CMake) as soon as non-trivial logic appears (e.g., checksum calculation, ICMP packet building/parsing).

### Running tests

Once tests exist and have been registered with CTest, run them from the build directory:

```bash
ctest --test-dir cmake-build-debug --output-on-failure
```

### Adding a new test (CTest pattern)

Recommended structure:

- put test sources under `tests/`
- create a dedicated test executable per concern (or a single test runner if it grows)
- wire it in `CMakeLists.txt` using `enable_testing()` + `add_test()`

Minimal example (compile-and-run smoke test):

```cmake
enable_testing()

add_executable(ping_smoke_test tests/ping_smoke_test.cpp)
target_compile_options(ping_smoke_test PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME ping_smoke_test COMMAND ping_smoke_test)
```

Then:

```bash
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug --target ping_smoke_test
ctest --test-dir cmake-build-debug -R ping_smoke_test --output-on-failure
```

Note: for this issue, a temporary `ping_smoke_test` was created and executed successfully via the commands above, then removed to keep the repo minimal.

### What to test next (project-specific)

Given the raw-socket requirement, prefer unit-testing pure functions and packet routines without `sudo`:

- `checksum()` over byte buffers
- ICMP Echo Request construction (type/code/identifier/sequence)
- parsing ICMP Echo Reply (including bounds checks)
- timeouts / retry logic (where feasible)

Keep anything that requires real raw sockets as an **opt-in integration test** (it will require `sudo` and may be flaky across CI environments).

## Development notes (macOS raw sockets)

- `socket(AF_INET, SOCK_RAW, IPPROTO_ICMP)` typically requires root on macOS.
- When debugging permission issues, validate the process is actually running under `sudo` and that the error comes from `socket()` (current code uses `perror("socket")`).
- The codebase currently uses `-Wall -Wextra -Wpedantic` in CMake; keep new code warning-clean.

## Code style / conventions

- Language level: C++20 (enforced by CMake).
- Prefer small, testable functions for protocol logic (packet build/parse/checksum) and keep OS calls (socket/sendto/recvfrom) at the edges.