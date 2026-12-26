// Regression: no flash writes on worker startup, allocation failure, or a stale display acknowledgment.
#include "host/check.h"
#include <stdio.h>
#include "firmware/update_gate.h"
// Restart now never resets the chip under a radio job, and no job starts once the radio is the restart's.
static void restartGate() {
  net::RestartGate restart;
  std::atomic<bool> radio{false};
  assert(!restart.due(radio, 1000) && !radio);   // nobody asked: the radio stays free
  radio = true;                                  // a telemetry upload
  restart.ask(1000);
  assert(restart.pending() && !restart.due(radio, 990) && !restart.due(radio, 20000));
  radio = false;
  assert(restart.due(radio, 20001) && radio);
  net::RestartGate off;                          // Back while it waits: no restart, and the radio stays free
  off.ask(1000); off.cancel(); radio = false;
  assert(!off.pending() && !off.due(radio, 90000) && !radio);
  radio = true;
  net::RestartGate stuck;                        // a job that never ends holds it off only so long, from the first tap
  stuck.ask(0xFFFFFF00u); stuck.ask(0xFFFFFFF0u);
  assert(!stuck.due(radio, 0xFFFFFF00u + net::RestartGate::WAIT_MS - 1));
  assert(stuck.due(radio, 0xFFFFFF00u + net::RestartGate::WAIT_MS));
}
int main() {
  // A missing slot, an unknown length or a byte past the inactive partition must never reach Update.begin.
  constexpr unsigned slot = 0x7F0000;
  assert(net::fitsUpdate(200, slot, slot));
  assert(!net::fitsUpdate(200, slot + 1, slot) && !net::fitsUpdate(200, 1, 0));
  assert(!net::fitsUpdate(200, -1, slot) && !net::fitsUpdate(200, 0, slot));
  assert(!net::fitsUpdate(206, 4096, slot));
  net::UpdateGate gate;
  gate.acknowledge(true);
  gate.request();
  assert(gate.requested() && !gate.ready() && !gate.failed());
  gate.acknowledge(true);
  assert(gate.ready());
  gate.release();
  gate.acknowledge(true);
  gate.request();
  assert(!gate.ready());
  gate.acknowledge(false);
  assert(gate.failed() && !gate.ready());
  gate.acknowledge(true);   // allocation failure must not become permission to write flash
  assert(gate.failed());
  gate.release();
  assert(!gate.requested());
  gate.request(); gate.release();   // task could not be allocated
  gate.acknowledge(true);
  assert(!gate.ready() && !gate.requested());
  gate.request(); gate.acknowledge(true);
  assert(gate.cancel() && gate.cancelled());
  assert(!gate.beginCommit());   // a cancellation accepted at the final byte must prevent installing the image
  gate.release(); gate.request(); gate.acknowledge(true);
  assert(gate.beginCommit() && gate.committing());
  assert(!gate.cancel() && !gate.cancelled());   // never report Stopping once verification/boot selection begins
  gate.release();
  restartGate();
  puts("update gate: startup, allocation failure and stale acknowledgments passed");
}
