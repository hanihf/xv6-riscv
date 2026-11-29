#include "kernel/types.h"
#include "user/user.h"

static int
start_worker(int read_fd, int write_fd, char name)
{
  int pid = fork();
  if (pid != 0)
    return pid;

  close(read_fd);
  int previous = -1;
  for (int samples = 0; samples < 15; ) {
    int now = uptime();
    if (now != previous) {
      previous = now;
      write(write_fd, &name, 1);
      samples++;
    }
  }
  close(write_fd);
  exit(0);
}

int
main(void)
{
  int fds[2];
  char trace[31] = {0};

  if (pipe(fds) < 0)
    exit(1);

  int a = start_worker(fds[0], fds[1], 'A');
  int b = start_worker(fds[0], fds[1], 'B');
  close(fds[1]);
  if (a < 0 || b < 0) {
    fprintf(2, "rrtest: fork failed\n");
    exit(1);
  }

  printf("Waiting for both workers to reach queue 1...\n");
  int start = uptime();
  while (uptime() - start < 1602) {
  }

  int n = 0;
  while (n < 30) {
    int got = read(fds[0], trace + n, 30 - n);
    if (got <= 0)
      break;
    n += got;
  }
  close(fds[0]);
  wait(0);
  wait(0);
  printf("RR trace: %s\n", trace);
  exit(n == 30 ? 0 : 1);
}
