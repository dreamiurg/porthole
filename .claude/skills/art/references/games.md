# Art: what to know per game

## Pets Club

- The dog is one rig with a few knobs, so every pose exists in every size and breed. Turn a knob instead of painting
  pixels.
- It always faces right; the game flips it. Colours come from the shared 32. Never add a 33rd, because every indexed
  game uses that palette.
- Check the smallest puppy first. If the outline breaks or the shape stops reading there, the pose fails.
- **Changing a pose moves its anchors** (head, body, tail, eyes). The game places hats and mud by them, and nothing
  fails to compile when they shift. Compare them before and after, and look at a dog in a hat.
- The preview sheet is `build/art/sheet.png` and needs Pillow.

## Biscuit

- Scenes and discovery pictures come from its Node tool in `games/biscuit/tools/art/`. The output has to match byte for byte, so use
  the Node version in `.tool-versions`; another one packs the same picture differently and fails.
- A discovery picture shows the relationship being explained: a comparison, a process, a scale. A decorative symbol does
  not earn its place. For history and culture, check forms and orientation, and never invent writing.
- The launcher icon is indexed like all the others, although the game is not.
- Adding a letter to a font is rare and needs `npx lv_font_conv@1.5.3`.

## Pumpkin Hide & Seek

- The room is drawn in code. Only the cake and the ghost are generated, because neither has poses.
- Ask for large square pixels, no smoothing, the game's own colours and outline, on flat pure `#00FF00`, so the
  background can be cut out. The prompts used are in `games/pumpkin-hide-seek/tools/gpt_art.py`.
- With Codex's image tool: `codex exec --skip-git-repo-check --ephemeral -C <scratch> -s workspace-write "<prompt>"`.
- Its screens are compared pixel by pixel; the game's brief says how to update them.

## Kingdom

- Use the approved originals directly and record where each crop came from (`art/README.md`). Do not redraw them in
  code.
