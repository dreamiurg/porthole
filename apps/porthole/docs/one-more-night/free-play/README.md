# Explore playtest

![Globe, boat clue, tile swap, reward, passport and next stop](pr.png)

Two independent simulator players used fresh profiles, the 480 px round
display, and ordinary presses and drags. They had no source or walkthrough.
The build used the released Island pack `d40eee5d06a90e89`. All inputs here
are synthetic.

- Kit, 7, reads short sentences and misses small targets. Try both countries
  and decide whether to return. Kit followed the duck and tried the puzzle
  before the last photo in Alfama. That order hid the reward. Both orders
  now show the local stamp and offer Passport. The heart light no longer
  sends an edge touch back. At the harbour, the hint brackets extended past
  the area restored by the next frame. The simulator caught those pixels
  after the fifth find. Replaying the same touches passed after the fix.
- Jo, 8, reads fluently and tries the edges of objects. Find a collection,
  visit another place and come back. Jo finished Husavik and Horta in
  opposite orders. The boat hint in Horta overlapped Puzzle and the upper
  stair missed. The frame moved up and the stairs now accept both ends of
  the tested approach. The passport now has a distinct cover. In the final
  independent pass both edge taps scored, the stamp appeared, and the
  passport carried it into Iceland.

[Final touches](inputs.txt) start at the title. Each pair is a tap in physical
pixels with 60 ms down and 1100 ms between gestures. Replaying them after
the last code cleanup matched all 33 frames pixel for pixel. The gallery
shows frames 5, 7, 20, 30, 31 and 32.

[Queue rehearsal](route.txt) uses logical coordinates with the host simulator.
A reviewer given only the sanitized route identified the Lisbon miss, hint,
reference peek, five swaps, Iceland detour and passport return to one find.
The review cannot establish why the player left or whether they enjoyed it.
A separate offline Chromium run using the WebAssembly emulator restored
the exact puzzle image after a reload. Device timing and actual repeat play
remain untested.
