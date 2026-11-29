#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pinfo.h"
#include "user/user.h"

static struct pinfo rows[NPROC];

int
main(void)
{
  int child = fork();
  if (child < 0) {
    fprintf(2, "FAIL: fork\n");
    exit(1);
  }
  if (child == 0)
    exit(0);

  int expected = 3;
  int last_tick = -1;
  int start = uptime();

  while (expected > 0) {
    int elapsed = uptime() - start;
    if (elapsed > 1650)
      break;
    if (elapsed == last_tick)
      continue;
    last_tick = elapsed;

    int count = getprocs(rows, NPROC);
    if (count < 0) {
      fprintf(2, "FAIL: getprocs\n");
      break;
    }

    for (int i = 0; i < count; i++) {
      if (rows[i].pid == child && rows[i].queue_level == expected) {
        printf("tick=%d  child=%d  queue=%d  wait=%d\n",
               elapsed, child, expected, rows[i].wait_ticks);
        expected--;
        break;
      }
    }
  }

  wait(0);
  if (expected != 0) {
    fprintf(2, "FAIL: did not observe queue %d\n", expected);
    exit(1);
  }
  printf("PASS: observed aging from queue 3 to 2 to 1\n");
  exit(0);
}
