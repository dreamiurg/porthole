# Beta and stable

Every merge that changes an app ships a **beta**: a GitHub pre-release with the next patch version
(0.38.1, 0.38.2, ...). Promotion to **stable** rebuilds a beta's commit as the next minor version (beta
0.38.7 becomes 0.39.0), makes it GitHub's "Latest" and moves the `stable` branch to it. The next beta
is 0.39.1. Beta boards skip 0.39.0: it is code they already run.

- The **Promote** workflow runs each morning. It promotes the newest beta that has been out for 72 hours,
  is newer than stable, and is not yanked. So stable trails beta by about three days.
- To keep a broken beta off stable, open Actions, pick **Yank**, and run it with the tag and what is
  wrong. Its title gets "(yanked)" and Promote skips it.
- To promote now, run **Promote** by hand. With a tag it promotes that tag; with no tag, the newest
  beta that is not yanked, whatever its age.
- To roll stable back, promote an older tag. The old code goes out as the next minor version, so every
  stable board takes it. Betas after a rollback still carry `main`; yank them until the fix lands.
- A promotion can only tag a commit whose workflow files some branch still has. Each beta leaves such a
  branch, `workflows/<hash>`, for about two weeks. To promote an older tag, first run
  `git push origin <tag>^{commit}:refs/heads/workflows/rollback`, and delete that branch afterwards.
- If the daily run fails, it opens an issue, "The daily promotion to stable failed".

Each release also has `<app>-<version>-ota.bin` (the app image alone) and `<app>-version.txt` (the bare
version string) for boards that update themselves. A rolling `<app>-beta` pre-release holds a copy of the
newest `<app>-version.txt`, and beta boards read it there. `tools/check_channel.sh porthole stable|beta`
finds a channel's version and image the same way a board does. The release and promote workflows run it
after they publish.

Releases are automatic. After CI passes on `main`, each new `feat:` or `fix:` in an app makes a new
patch version of that app, published as a beta with notes and a flashable factory image. See
[Releases](https://github.com/dreamiurg/porthole/releases).

## Browser builds

Each versioned Porthole release publishes its emulator and ESP32-S3 factory image together. Resolve stable from [the latest release’s version file](https://github.com/dreamiurg/porthole/releases/latest/download/porthole-version.txt) and beta from [the rolling beta version file](https://github.com/dreamiurg/porthole/releases/download/porthole-beta/porthole-version.txt). For version `X.Y.Z`, fetch `porthole-web.json` from `https://github.com/dreamiurg/porthole/releases/download/porthole-vX.Y.Z/`.

The manifest carries schema version 1, the firmware version, the source commit and a `files` object keyed by `porthole.js`, `porthole.wasm` and `factory.bin`. For each file, download its `name` from the same release and verify its hex `sha256`. Serve the loader and module side by side as `porthole.js` and `porthole.wasm`. The factory image flashes to ESP32-S3 at offset zero.

To add browser assets to an existing release, run **Backfill browser release** with its existing version number. It builds that exact tag and publishes the manifest after both browser files are in place.

[porthole.games](https://porthole.games/) is the only website; it is built from its own repository and reads the channels above at build time. Its production Vercel Deploy Hook lives in the repository Actions secret `PORTHOLE_SITE_DEPLOY_HOOK`. After a successful Release, Promote or Yank on main, **Refresh the product site** requests a rebuild. A missing secret or a failed request fails that workflow so a stale site is noticed; the firmware release stays available either way.
