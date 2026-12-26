# ArduinoJson for the host tests

`ArduinoJson.h` is the single-header release of [ArduinoJson 7.4.2](https://github.com/bblanchon/ArduinoJson/releases/tag/v7.4.2)
(MIT, `ArduinoJson-LICENSE.txt`), SHA-256 `a05ac98f4481d2398c103ca5ffcce8e2fcd7fa2fa1d8d9f38d5757454f448d97` before the
change below. The board gets the same version from `lib_deps` in `platformio.ini`; this copy lets the host tests read
JSON as the board does without PlatformIO. Update both together: `firmware/radar_planes.h` refuses any other version.

One local change: `CollectionIterator()` also sets `nextId_`. Nothing reads it from an empty iterator, but gcc 13 cannot
tell under the sanitizers, and warnings are errors here.
