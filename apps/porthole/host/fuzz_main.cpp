// libFuzzer's entry for the parsers' targets (host/fuzz.h): `make fuzz` builds build/fuzz/porthole-fuzz with clang
// (-fsanitize=fuzzer,address,undefined) and runs each target on its committed corpus. The target is FUZZ_TARGET:
//   FUZZ_TARGET=rally build/fuzz/porthole-fuzz build/fuzz/corpus/rally host/fuzz/rally
// A crash file it writes replays with any compiler, under the sanitizers to see what they saw:
// build/host/asan/test_fuzz --target rally CRASH; once fixed, commit it
// as host/fuzz/<target>/crash-<name> and every `make test` replays it.
#include "host/check.h"
#include <stdio.h>
#include <stdlib.h>
#include "host/fuzz.h"

static const fuzz::Target* g_target = nullptr;

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  g_target = fuzz::target(getenv("FUZZ_TARGET"));
  if (g_target) return 0;
  fprintf(stderr, "FUZZ_TARGET must name one of:");
  for (const fuzz::Target& t : fuzz::TARGETS) fprintf(stderr, " %s", t.name);
  fprintf(stderr, "\n");
  exit(2);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  g_target->run(data, size);
  return 0;
}
