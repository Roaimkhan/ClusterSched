// gen_jobs.cpp - writes data/jobs_large.txt with a fixed seed (spec section 17):
// 40 jobs, submit ticks 0..30, GPUs from 0/1/2/4/8 (8 rare), memory 8..200,
// duration 2..12, priority 1..5, and three dependency chains of 3 jobs each.
// Run once from the repository root and commit the generated file.

#include <cstdio>
#include <cstdlib>

// Weighted GPU count: 8-GPU jobs are rare. O(1).
static int pickGpus() {
  int r = rand() % 100;
  if (r < 15) return 0;
  if (r < 45) return 1;
  if (r < 75) return 2;
  if (r < 95) return 4;
  return 8;
}

int main(int argc, char** argv) {
  const char* path = argc > 1 ? argv[1] : "data/jobs_large.txt";
  srand(42);  // fixed seed: regenerating always produces the same committed file
  FILE* f = fopen(path, "w");
  if (f == nullptr) {
    fprintf(stderr, "gen_jobs: cannot write %s\n", path);
    return 1;
  }
  fprintf(f, "# id name gpus memGB duration priority submitTick deps\n");

  int id = 1;
  // Three short dependency chains of 3 jobs each; children share the head's
  // submit tick so they genuinely wait on their parents.
  for (int chain = 0; chain < 3; chain++) {
    int submit = rand() % 31;
    int prevId = -1;
    for (int k = 0; k < 3; k++) {
      int gpus = pickGpus();
      int mem = 8 + rand() % 193;
      int dur = 2 + rand() % 11;
      int pri = 1 + rand() % 5;
      if (prevId < 0) {
        fprintf(f, "%d chain%d-%d %d %d %d %d %d -\n", id, chain + 1, k + 1, gpus, mem, dur, pri,
                submit);
      } else {
        fprintf(f, "%d chain%d-%d %d %d %d %d %d %d\n", id, chain + 1, k + 1, gpus, mem, dur, pri,
                submit, prevId);
      }
      prevId = id;
      id++;
    }
  }

  // The remaining independent jobs.
  for (; id <= 40; id++) {
    int gpus = pickGpus();
    int mem = 8 + rand() % 193;
    int dur = 2 + rand() % 11;
    int pri = 1 + rand() % 5;
    int submit = rand() % 31;
    fprintf(f, "%d job-%02d %d %d %d %d %d -\n", id, id, gpus, mem, dur, pri, submit);
  }

  fclose(f);
  printf("gen_jobs: wrote 40 jobs to %s\n", path);
  return 0;
}
