# Patches

The patches in this directory are applied by `zopen build` to the
`llvm-project` sources (the libomp runtime is in `openmp/`).

Each change has one of these labels:

- **Upstream**: a fix or feature that belongs in the upstream project (LLVM); we want to send it there.
- **Port**: needed only for this z/OS port (zopen build, zoslib, packaging); it stays here.
- **Compiler**: a workaround for IBM Open XL C/C++ 2.1 (clang 18), the compiler on some development systems. The Jenkins builds use C/C++ for Open Enterprise Languages 3 (OEL 3); check whether OEL 3 still needs it and drop it if not.
- **Check**: the reason is not documented or may be gone; check whether it is still needed.

| Patch | Label | What and why |
|---|---|---|
| `zos-vsnprintf-positional.patch` | Upstream | The `vprintf` family of the z/OS C library rejects positional arguments (`%1$s`) and returns -1 (`snprintf` accepts them). The libomp message catalog uses them throughout, so `__kmp_str_buf_vprint` retried forever with a buffer that never grew: any OpenMP program hung in its first runtime call. `KMP_VSNPRINTF` now resolves the positions on z/OS (`d`, `i`, `u`, `x`, `X`, `o`, `c`, `s`, `p`, with `l`/`ll`); formats without positions go straight to `vsnprintf`. |
| `zos-sigismember.patch` | Upstream | `__kmp_remove_one_handler` treated any non-zero `sigismember()` result as "member". For a signal number the system does not define, `sigismember()` returns -1 (z/OS does not use every number below `NSIG`), so libomp called `sigaction()` for it and aborted with EINVAL at the first parallel region. Only 1 counts now. Not z/OS specific. |
| `runtime_cmake.patch` | Check | `runtime/cmake/config-ix.cmake`: sets `CMAKE_USE_PTHREADS_INIT` before `find_package(Threads)`, because the CMake test for pthreads in the C library fails on z/OS. |
| `runtime_src.patch` | Upstream | The z/OS platform support for the runtime, see below. |

## `runtime_src.patch`

Most of it belongs upstream as "z/OS support for libomp"; the items marked
otherwise should be checked first.

| File | Label | Change |
|---|---|---|
| `kmp_platform.h` | Upstream | `KMP_OS_ZOS` (from `__MVS__`), counted as a Unix OS. |
| `CMakeLists.txt`, `kmp_invoke_microtask.cpp` | Upstream | No `z_Linux_asm.S` on z/OS (its s390x code is for Linux); `__kmp_invoke_microtask` comes from the generic C version in `kmp_invoke_microtask.cpp`. That version handles at most 15 arguments of the outlined function (one per shared variable); on z/OS it calls the function with 64 argument slots instead, unused ones NULL, which is safe with XPLINK because the caller owns the argument area. |
| `kmp.h`, `kmp_runtime.cpp`, `kmp_ftn_entry.h` | Upstream | z/OS joins the generic Unix paths: spin-wait defaults, reduction method selection, `omp_get_thread_num()` through `__kmp_entry_gtid()`. |
| `kmp_affinity.cpp` | Upstream | `KMPAffinity::pick_api()` only when affinity is supported (it is not on z/OS). |
| `kmp_os.h`, `ompt-general.cpp` | Upstream | `dlsym(NULL, ...)` instead of `RTLD_DEFAULT`/`RTLD_NEXT`, which z/OS does not have. |
| `kmp_safe_c_api.h`, `kmp_wrapper_malloc.h`, `kmp_wrapper_getpid.h`, `z_Linux_util.cpp` | Upstream | Headers z/OS does not have (`alloca.h`, `sys/syscall.h`) and functions it provides differently: `alloca` is `__builtin_alloca`, the thread id is `pthread_self()`, the processor count comes from `sysconf(_SC_NPROCESSORS_ONLN)`, `pthread_t` is a structure, `struct rusage` has no `ru_maxrss` and friends. `__kmp_is_address_mapped` and `__kmp_get_load_balance` are stubs for now. |
| `kmp_config.h.cmake` | Upstream | No `KMP_USE_SHM` on z/OS (the port builds the static library only). |
| `kmp_os.h` | Compiler | `KMP_THREAD_LOCAL` is empty on z/OS. The runtime does not use it here (no `KMP_TDATA_GTID`, no stats), and Open XL 2.1 does support `__thread`; check whether `__thread` can be used. |
| `ompt-specific.cpp` | Compiler | Emulated thread-local storage (`__tlssim` from zoslib) for the OMPT unique id. OMPT is disabled in this build (`LIBOMP_OMPT_SUPPORT=FALSE`). |
| `kmp_barrier.h` | Check | Does not use `aligned_alloc` on z/OS. |
| `kmp_lock.h` | Check | Braces around the members of `KMP_TICKET_LOCK_INITIALIZER` (they are `std::atomic`). |
