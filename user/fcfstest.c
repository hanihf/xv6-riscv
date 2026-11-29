#include "kernel/types.h"
#include "user/user.h"

static void
busy_ticks(int duration)
{
  int start = uptime();
  while (uptime() - start < duration) {
  }
}

static int
start_worker(int read_fd, int write_fd, char first, char last)
{
  int pid = fork();
  if (pid == 0) {
    close(read_fd);
    write(write_fd, &first, 1);
    busy_ticks(8);
    write(write_fd, &last, 1);
    close(write_fd);
    exit(0);
  }
  return pid;
}

int
main(void)
{
  int fds[2];
  char order[5] = {0};

  if (pipe(fds) < 0)
    exit(1);

  int a = start_worker(fds[0], fds[1], 'A', 'a');
  busy_ticks(2);
  int b = start_worker(fds[0], fds[1], 'B', 'b');
  close(fds[1]);

  int n = 0;
  while (n < 4) {
    int received = read(fds[0], order + n, 4 - n);
    if (received <= 0)
      break;
    n += received;
  }
  close(fds[0]);
  if (a >= 0)
    wait(0);
  if (b >= 0)
    wait(0);

  printf("Observed order: %s\n", order);
  if (a < 0 || b < 0 || strcmp(order, "AaBb") != 0) {
    printf("FAIL: expected AaBb\n");
    exit(1);
  }
  printf("PASS: A finished before B started\n");
  exit(0);
}
