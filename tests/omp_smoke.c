/* Smoke test for the libomp runtime on z/OS.
 * Prints "OK <name>" or "FAIL <name>" per check and "done" at the end;
 * zopen_check_results in buildenv counts these lines. */
#include <omp.h>
#include <stdio.h>
#include <string.h>

static int fails = 0;
static void check(const char *name, int ok) {
  printf("%s %s\n", ok ? "OK" : "FAIL", name);
  fflush(stdout);
  if (!ok)
    fails++;
}

static int tp = -1;
#pragma omp threadprivate(tp)

static long fib(int n) {
  long a, b;
  if (n < 2)
    return n;
#pragma omp task shared(a) if (n > 15)
  a = fib(n - 1);
#pragma omp task shared(b) if (n > 15)
  b = fib(n - 2);
#pragma omp taskwait
  return a + b;
}

int main(void) {
  const int want = 4; /* threads requested by every parallel region */
  int nt = 0, i;

  check("omp_get_max_threads", omp_get_max_threads() >= 1);

  /* More than 6 shared variables: exercises __kmp_invoke_microtask with a
     long argument list (the outlined function gets one argument per
     variable). */
  {
    int v1 = 1, v2 = 2, v3 = 3, v4 = 4, v5 = 5, v6 = 6, v7 = 7, v8 = 8,
        v9 = 9, v10 = 10;
    int seen[64];
    long total = 0;
    int distinct = 0;
    memset(seen, 0, sizeof seen);
#pragma omp parallel num_threads(want) shared(v1, v2, v3, v4, v5, v6, v7, v8, \
                                              v9, v10, seen, nt)              \
    reduction(+ : total)
    {
      total += v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10;
      seen[omp_get_thread_num()] = 1;
#pragma omp single
      nt = omp_get_num_threads();
    }
    for (i = 0; i < 64; i++)
      distinct += seen[i];
    check("parallel region", nt == want);
    check("10 shared variables", total == 55L * nt);
    check("distinct thread numbers", distinct == nt);
  }

  {
    int counter = 0, acounter = 0;
#pragma omp parallel num_threads(want)
    {
      int k;
      for (k = 0; k < 1000; k++) {
#pragma omp critical
        counter++;
#pragma omp atomic
        acounter++;
      }
    }
    check("critical", counter == 1000 * want);
    check("atomic", acounter == 1000 * want);
  }

  {
    int phase[64], ok = 1;
    memset(phase, 0, sizeof phase);
#pragma omp parallel num_threads(want)
    {
      int k;
      phase[omp_get_thread_num()] = 1;
#pragma omp barrier
      for (k = 0; k < omp_get_num_threads(); k++)
        if (phase[k] != 1) {
#pragma omp atomic write
          ok = 0;
        }
    }
    check("barrier", ok);
  }

  {
    int ok = 1;
#pragma omp parallel num_threads(want)
    {
      tp = omp_get_thread_num();
#pragma omp barrier
      if (tp != omp_get_thread_num()) {
#pragma omp atomic write
        ok = 0;
      }
    }
    check("threadprivate", ok);
  }

  {
    long f = 0;
#pragma omp parallel num_threads(want)
#pragma omp single
    f = fib(25);
    check("tasks", f == 75025);
  }

  /* More than 15 shared variables: the generic LLVM invoker stops at 15
     arguments; z/OS passes up to 64. */
  {
    int w[20], *p[20];
    long total = 0;
    for (i = 0; i < 20; i++) {
      w[i] = i + 1;
      p[i] = &w[i];
    }
    {
      int *p0 = p[0], *p1 = p[1], *p2 = p[2], *p3 = p[3], *p4 = p[4],
          *p5 = p[5], *p6 = p[6], *p7 = p[7], *p8 = p[8], *p9 = p[9],
          *p10 = p[10], *p11 = p[11], *p12 = p[12], *p13 = p[13],
          *p14 = p[14], *p15 = p[15], *p16 = p[16], *p17 = p[17],
          *p18 = p[18], *p19 = p[19];
#pragma omp parallel num_threads(want) reduction(+ : total)                   \
    shared(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14,  \
           p15, p16, p17, p18, p19)
      total += *p0 + *p1 + *p2 + *p3 + *p4 + *p5 + *p6 + *p7 + *p8 + *p9 +
               *p10 + *p11 + *p12 + *p13 + *p14 + *p15 + *p16 + *p17 +
               *p18 + *p19;
    }
    check("20 shared variables", total == 210L * want);
  }

  {
    long s = 0, ref = 0;
#pragma omp parallel for num_threads(want) schedule(dynamic, 7) reduction(+ : s)
    for (i = 0; i < 100000; i++)
      s += i % 7;
    for (i = 0; i < 100000; i++)
      ref += i % 7;
    check("for schedule(dynamic) reduction", s == ref);
  }

  {
    /* two active levels: each outer thread runs an inner team of 2 */
    int inner = 0;
    omp_set_max_active_levels(2);
#pragma omp parallel num_threads(2)
    {
#pragma omp parallel num_threads(2)
      if (omp_get_active_level() == 2 && omp_get_num_threads() == 2) {
#pragma omp atomic update
        inner++;
      }
    }
    check("nested parallel", inner == 4);
  }

  check("omp_get_wtime", omp_get_wtime() > 0.0);

  printf("done\n");
  return fails != 0;
}
