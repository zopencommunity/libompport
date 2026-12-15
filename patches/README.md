# Patches (STABLE line)

The patches in this directory are applied by `zopen build` (STABLE line) to the
`openmp-<version>.src` tarball.

This line is known to be broken at run time: any OpenMP program hangs in its
first runtime call, and parallel regions fail in `sigaction()`. The fixes and
the description of each change are in `../dev-patches/` (DEV line, LLVM 23).
They move here once the DEV line works on Jenkins.

| Patch | What |
|---|---|
| `runtime_cmake.patch` | `CMAKE_USE_PTHREADS_INIT` for `find_package(Threads)` on z/OS. |
| `runtime_src.patch` | z/OS platform support for the runtime; see `../dev-patches/README.md`. Its `__kmp_invoke_microtask` breaks with more than 6 shared variables at `-O2` and above (the DEV line uses the generic C version instead). |
