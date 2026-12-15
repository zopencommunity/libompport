[![Automatic version updates](https://github.com/zopencommunity/libompport/actions/workflows/bump.yml/badge.svg)](https://github.com/ZOSOpenTools/libompport/actions/workflows/bump.yml)

# libomp

LLVM's OpenMP runtime library

### Status (z/OS)

| Build line | LLVM | Status |
|---|---|---|
| STABLE | 21.1.8 | builds, but **not usable**: OpenMP programs hang in their first runtime call |
| DEV | 23.1.7 | runtime works (see below); compiling OpenMP programs needs a compiler that handles `-fopenmp` |

The DEV line fixes the runtime (see [dev-patches/README.md](dev-patches/README.md)).
A smoke test (`tests/omp_smoke.c`, run by `zopen build`) covers parallel
regions with many shared variables, critical, atomic, barrier, threadprivate,
tasks, dynamic loop scheduling with reduction, and nested parallelism. It passes
with 1, 4 and 8 threads when the test program is compiled through LLVM IR with
its unnamed globals renamed, a workaround for the compiler problem below.

Known issue: IBM Open XL C/C++ 2.1 (clang 18.1.8) aborts on any source compiled
with `-fopenmp`:

```
Assertion failed: GV->hasName() && "Cannot put unnamed value in ADA"
```

For OpenMP, clang creates unnamed private globals (the `ident_t` source location
structures), and the z/OS backend cannot put them into the ADA. Whether IBM C/C++
for Open Enterprise Languages 3 (OEL 3) has the same problem is open; the smoke
test reports a compile failure until a compiler that handles `-fopenmp` is used.

Programs that use libomp link `libomp.a`, zoslib and the C++ runtime; link with
`ibm-clang++64` (or add the C++ runtime) even for C programs.

# Installation and Usage

Use the zopen package manager ([QuickStart Guide](https://zopen.community/#/Guides/QuickStart)) to install:
```bash
zopen install libomp
```

# Building from Source

1. Clone the repository:
```bash
git clone https://github.com/zopencommunity/libompport.git
cd libompport
```
2. Build using zopen:
```bash
zopen build -vv                 # DEV line (default): LLVM 23.1.7, with the runtime fixes
zopen build -vv -build STABLE   # STABLE line: LLVM 21.1.8
```

See the [zopen porting guide](https://zopen.community/#/Guides/Porting) for more details.

# Documentation


# Troubleshooting

# Contributing
Contributions are welcome! Please follow the [zopen contribution guidelines](https://github.com/zopencommunity/meta/blob/main/CONTRIBUTING.md).
