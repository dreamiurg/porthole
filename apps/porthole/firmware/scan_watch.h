// Counts what makes the picture jump. The panel scans two small buffers in internal RAM; an interrupt refills each from
// the frame while the other is on its way out. A refill that ends after the scan came back to its buffer shows old rows,
// and one that never ran moves every row below it until the next refresh. Serial "M" prints the counts.
#pragma once
#include <stdint.h>
namespace scan_watch {
void vsync();   // from the panel's vsync callback, before the driver's own check for a short refresh
void print();   // since the last print
}
