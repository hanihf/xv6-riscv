#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pinfo.h"
#include "user/user.h"

static struct pinfo rows[NPROC];

static void
fail(const char *message)
{
  fprintf(2, "FAIL: %s\n", message);
  exit(1);
}

static int
worker(char label, int burst, int ready[2], int gate[2], int result[2])
{
  int pid = fork();
  if (pid < 0)
    fail("fork");
  if (pid > 0)
    return pid;

  close(ready[0]);
  close(gate[1]);
  close(result[0]);

  char status = setsjf(burst, 100) == 0 ? 'Y' : 'N';
  write(ready[1], &status, 1);
  close(ready[1]);

  char token;
  if (status != 'Y' || read(gate[0], &token, 1) != 1)
    exit(1);

  write(result[1], &label, 1);
  exit(0);
}

int
main(void)
{
  int ready[2], gate[2], result[2];
  if (pipe(ready) < 0 || pipe(gate) < 0 || pipe(result) < 0)
    fail("pipe");

  int long_pid = worker('L', 9, ready, gate, result);
  int short_pid = worker('S', 2, ready, gate, result);
  close(ready[1]);
  close(gate[0]);
  close(result[1]);

  for (int i = 0; i < 2; i++) {
    char status;
    if (read(ready[0], &status, 1) != 1 || status != 'Y')
      fail("setsjf");
  }
  close(ready[0]);

  printf("Waiting for both workers to reach queue 2...\n");
  write(gate[1], "go", 2);
  close(gate[1]);

  int start = uptime();
  int last = -1;
  int both_ready = 0;
  while (uptime() - start < 900) {
    int now = uptime();
    if (now == last)
      continue;
    last = now;

    int count = getprocs(rows, NPROC);
    if (count < 0)
      fail("getprocs");

    int seen = 0;
    for (int i = 0; i < count; i++) {
      struct pinfo *p = &rows[i];
      if (p->queue_level != 2 || p->confidence != 100)
        continue;
      if (p->pid == long_pid && p->burst_time == 9)
        seen++;
      if (p->pid == short_pid && p->burst_time == 2)
        seen++;
    }
    if (seen == 2) {
      both_ready = 1;
      break;
    }
  }

  char order[3] = {0};
  for (int i = 0; i < 2; i++) {
    if (read(result[0], &order[i], 1) != 1)
      fail("missing worker result");
  }
  close(result[0]);
  wait(0);
  wait(0);

  printf("Observed order: %s\n", order);
  if (!both_ready)
    fail("did not observe both workers in queue 2");
  if (strcmp(order, "SL") != 0)
    fail("shorter estimate was not selected first");

  printf("PASS: queue 2 selected burst 2 before burst 9\n");
  exit(0);
}
