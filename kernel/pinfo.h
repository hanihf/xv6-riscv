#ifndef XV6_PINFO_H
#define XV6_PINFO_H

struct pinfo {
  int pid;
  int ppid;
  int state;
  int queue_level;
  int wait_ticks;
  int burst_time;
  int confidence;
  uint64 sz;
  char name[16];
};

#endif
