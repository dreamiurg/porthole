// Datagrams between Portholes near each other, for games played together (os/party.h, Rally's Together race). The
// firmware sends them as ESP-NOW broadcasts on a fixed channel with no wifi network at all (net::Nearby in
// firmware/net.cpp), the sim as UDP between instances on this machine (host/sim.cpp), the tests through a hub in
// memory. Nothing here goes past the room: a frame reaches the boards in radio range, never the internet. Header-only.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace lan {

constexpr size_t MAX_PACKET = 250;   // one ESP-NOW v1 frame at most (every build interoperates at 250)

enum State : uint8_t {
  S_OFF,       // not started (or no link on this build: the browser emulator)
  S_NO_WIFI,   // the radio would not start (the sim: no free port)
  S_JOINING,   // waiting for the radio
  S_READY,     // listening: send() and recv() work
};

class Radio {
 public:
  virtual void start() = 0;   // take the radio and listen; a second call does nothing
  virtual void stop() = 0;    // the radio goes back to the updater
  virtual State state() = 0;
  virtual uint32_t self() = 0;   // this device's address (the board: the MAC's low 32 bits; 0 until S_READY)
  // One datagram to `to` (an address recv() reported), or to every device when to is 0. Dropped unless S_READY.
  // The board only broadcasts: a datagram for one device reaches them all, and the receiver checks who it is for.
  virtual void send(const void* data, size_t len, uint32_t to) = 0;
  // The next datagram waiting, its sender in *from; 0 when none. Datagrams can be lost, late or out of order.
  virtual size_t recv(void* buf, size_t cap, uint32_t* from) = 0;
  virtual int8_t rssi() { return 0; }   // dBm of the datagram recv() last returned; 0 where the radio can't tell

 protected:
  ~Radio() = default;
};

// The one radio, set by the firmware or the sim before the shell starts; nullptr reads as S_OFF.
inline Radio*& radioSlot() { static Radio* r = nullptr; return r; }
inline void setRadio(Radio* r) { radioSlot() = r; }
// Race together's switch (Device 3/3, "sys"/"together", on until a grown-up turns it off; the shell sets it at boot and
// on a toggle, so it reads off until then). Off, no game is given the radio, so nothing ever starts it: the board's
// ESP-NOW stays dark. The shell changes it only while no game is open, so a game's enter and leave see the same radio.
inline bool& enabledSlot() { static bool on = false; return on; }
inline void setEnabled(bool on) { enabledSlot() = on; }
inline bool enabled() { return enabledSlot(); }
inline Radio* radio() { return enabledSlot() ? radioSlot() : nullptr; }

}  // namespace lan
