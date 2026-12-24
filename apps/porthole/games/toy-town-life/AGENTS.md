# Toy Town Life: agent brief

Pretend play: dress a doll, pack a bag, visit School, the Cafe or the Park. Save namespace `toytown`, no sound. What was
decided and why: `docs/toy-town-life/design.md`; history and playtests: `docs/toy-town-life/README.md`.

- **A place to walk in.** Choices are pictures, speech is short, and no panel of prose covers the scene.
- **The background stays quiet**, or small figures disappear on the real screen.
- **Looks never affect how anything turns out.** No scores, no earning.
- **An outing or a repair counts once**, restarts included, and leaving never loses one.
- **Places, pages and style categories are saved by number.** Append only.
- **A frame is redrawn only when something it shows has changed.** New visible state has to take part in that decision,
  or the screen goes stale.

## Save

The two older sizes are frozen and still load. An unknown newer version is refused, never read as an old one.
