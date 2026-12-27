# Put Porthole on a board

The easiest way is the step-by-step guide at [porthole.games](https://porthole.games/).
This page has the same steps and the details behind them.

## Install from the browser

1. Connect the board to a computer over USB-C. Either port works.
2. Open [porthole.games](https://porthole.games/#install) in Chrome or Edge and press **Install**.
3. Pick the board in the list Chrome shows and wait about a minute.

A new board then asks who will play and offers to join your Wi-Fi.

The button writes the newest stable release, or the newest beta if you pick **Beta** above it, with [ESP Web Tools](https://esphome.github.io/esp-web-tools/). The
website build copies each channel’s checksummed factory image next to the installer, and
again after every release and promotion, so Stable installs what boards on Stable get and Beta what boards on Beta
get. A board installed from Beta still updates over Wi-Fi by its own Stable or Beta setting (below).

Installing again from the website keeps the players and saves on the board, and the page offers a backup first. Only
writing the factory file by hand (below) erases them.

If Chrome does not find the board, try another cable (some only charge) or the other USB-C port. If your board
has a BOOT button, hold it while you plug in the cable, then press **Install** again.

### By hand

1. Download `<app>-<version>-factory.bin` from the [releases](https://github.com/dreamiurg/porthole/releases).
2. Open [esptool-js](https://espressif.github.io/esptool-js/) in Chrome or Edge and connect the board.
3. Write the file at address `0x0`.

This erases the board, saved progress included. To keep saves, write the separate parts from
`<app>-<version>-web.zip` at the offsets in its `parts.json`. You can also
build from source and run `make flash` (see [development.md](development.md)). With esptool, from the unzipped parts:

```sh
esptool --chip esp32s3 write-flash 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin
```

esptool 4 spells the command `write_flash`. Do not give `--flash-mode` or `--flash-freq`. They change the
bootloader header, and a mode the board cannot run (`qio`) puts it in a watchdog reset loop. To recover,
write the parts again without those options.

## Put a backup back

The installer at [porthole.games](https://porthole.games/#install) offers a backup of the saves before it writes
anything: a file named `porthole-saves-<time>.bin`. Putting it back replaces every player, setting and save on the
board with the ones in the file.

You need [Python](https://www.python.org/downloads/) and a USB cable. Rename the backup to `backup.bin` and open a
terminal in its folder. On Windows, type `python` instead of `python3`.

1. Install Espressif's flashing tool:

   ```sh
   python3 -m pip install "esptool>=5"
   ```

2. Split the backup into the board's two save areas. They are not next to each other, so never write the whole file
   as one: it would overwrite the firmware.

   ```sh
   python3 -c "d=open('backup.bin','rb').read(); assert len(d)==53248, 'not a Porthole backup'; open('nvs.bin','wb').write(d[:20480]); open('nvs2.bin','wb').write(d[20480:])"
   ```

3. Connect the board, close any browser tab that uses it, and write the two parts:

   ```sh
   python3 -m esptool --chip esp32s3 write-flash 0x9000 nvs.bin 0xff8000 nvs2.bin
   ```

The board restarts with the players from the backup. Keep the files private: they can hold names, saved games and your
Wi-Fi password.

## Updates over Wi-Fi

You need the USB cable only once. After that, a board on your Wi-Fi updates itself.

![The players' screen with the gear at the bottom, Settings, the Wi-Fi list, an update ready to start, and the card that says what is new](updates.png)

Once a day, when nobody plays and the screen is dark, the board looks for a new version and downloads it.
The screen dims by itself after a few minutes. If someone wakes the screen, the download stops. It
continues the next time the screen is dark. The new version starts the next time someone switches the
board on, and each player sees a card with what is new for them. Saves and profiles stay. The update check sends nothing about
the players. Everything the board sends is listed in [network.md](network.md).

To give the board your Wi-Fi, use one of these:

- **On the board (easiest).** A new board asks during setup. Later, open Settings (below) and tap **Wifi**. Pick your network and type
  its password. The board tries it at once and keeps it only if it connects, or if you tap **Save anyway**.
  A network with no password skips the typing.
- **microSD card.** Make the file `/porthole/wifi.txt`. Put the network name on line 1 and the password on
  line 2. Put the card in the board and switch it on.
- **USB cable.** Open a serial monitor at 115200 baud on either USB-C port. Send `W`, the network name, a
  tab, and the password, for example `WHomeWiFi`, a tab, then your password.

## Settings

On the players' screen, tap the gear at the bottom. If it says "For grown-ups", hold the gear for 5 seconds. A
grown-up code, if you set one, is asked for next.

- **Wifi** lists the networks near the board.
- **Updates** shows the running and newest versions and lets you pick Stable or Beta. **Check now**
  downloads at once (about a minute, with a percentage and a Cancel control). **Restart now** appears when
  an update is ready.
- **Device**, then **About**, shows the version, the Wi-Fi, the SD card and other details.

The two update channels:

- **Stable** (the default) gets a beta once it has been out for three days and nobody yanked it.
- **Beta** gets each new version as soon as the release workflow builds it.

How betas become stable is in [releases.md](releases.md).
