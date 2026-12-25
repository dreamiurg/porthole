# Incremental SD assets

Games can keep their own file format and share the platform installer.
[Island](../apps/porthole/docs/one-more-night/design.md#releasing-the-art-pack)
is the first example. Firmware and saves have separate update paths.

## Build

Use Node 22 and import `compilePacks` and `packHeader` from
[asset-packs.mjs](asset-packs.mjs). Supply an ordered list of parts. Each
has a short alphanumeric name, a Buffer called `bytes` and an array of
`blocks` with sorted, non-overlapping byte offsets and lengths relative to
that file. The concatenation must match what the game reader expects.
Keep volatile indexes separate from stable data. Boundaries should follow
independently encoded items, such as compressed image strips. Use an empty
block list for a file that always transfers in full when changed.

Pass previous files in the same format as the second argument. For each
source the compiler matches identical blocks, merges contiguous copies and
reconstructs the target to check the result. It returns the ordered `parts`
for `packHeader(parts, namespace)` and a map of file IDs to bytes. Ship
the header with firmware and publish every map entry as `<id>.bin` under
one immutable release tag. Use a new tag if the set of supported sources
changes. The full files serve new installs and recovery.

## Install and read

In the device service, supply a stable game key, the generated table and
its length as an `assets::Bundle`. The existing network worker calls
`installAssets` in [net.cpp](../apps/porthole/firmware/net.cpp) while it
owns the mounted SD card. For another transport, poll
[assets::Update](../apps/porthole/os/asset_pack.h) with free space on the
volume. Stream each requested file through `write` and report missing
files with `unavailable`. Release the card before publishing a terminal
state. Use [assets::Reader](../apps/porthole/os/asset_reader.h) to read
the complete bundle as one address space.

Files live at `/porthole/<game>-<id>.bin`. On update a valid cached part
costs no network bytes. Otherwise the installer picks the smallest delta
with a matching local source, copies from SD and fills gaps from the
network. A missing or invalid delta falls back to one full part. Only
firmware specifies copy ranges and target hashes. Each staged file must
pass SHA-256 read-back before publication. The game can open the bundle
once all parts are present. Normal launches use the game's own read checks.

Budget space for all new parts at full size. Old versions stay available
for rollback. Cancellation discards only the staged file. A retry verifies
completed parts and restarts the interrupted part. The progress percentage
counts local writes and checks as well as downloaded data.

## Verify a release

Run `make check` for compiler, installer and reader tests. In the native
simulator test an empty card, a previous release with only the delta and
new files available, a damaged source with full files available and a
current card offline. Compare the concatenated installed parts byte for
byte against the original. Cancel during transfer, reopen, then exercise
content in each part.
