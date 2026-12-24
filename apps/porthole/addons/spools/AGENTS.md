# Spools: agent brief

A workshop add-on, not a game: touch a filament spool to an NFC reader and it is logged, and a computer on the home
network can fetch the list while the app is open. What was decided and why: `docs/spools/design.md`; exports:
`export.md`; rules for add-ons: `../README.md`.

- **The key salt never enters the repo, a fixture, a log or a chat.** It is set over serial and never printed back.
- **Test tags are made up**, with a test salt. Never commit a dump of a real spool.
- **Telemetry never carries a tag, a tag id or a spool.**
- **Reading is one small step a frame**, and a tag lifted halfway changes nothing.
- **A damaged piece of the log loses only its own spools.**
