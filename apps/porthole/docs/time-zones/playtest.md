# Time zone search: playtest

Persona: Marek, 41, an adult setting up a board. Simulated play in the headless simulator through visible controls,
not on a board. Setup: one profile, one canned network reply for the detected zone.

- Warsaw, Kyiv and Tokyo were each found by search, saved, and showed the right time.
- Searching for a city that is not offered gives "No matching zones". The way back (Common, then a listed zone) was
  found without help. The hint said "Try a city" to someone who had just typed one, so it now says "Try a big city
  nearby".
- A detected zone that has no name shows its offset, "UTC+3", and the right time.
- The zone picked by hand was still set after a restart.

Seen, and older than this change: "Factory" is offered as a zone, and a search also matches the hidden part of a zone's
name, so "o" lists Paris.
