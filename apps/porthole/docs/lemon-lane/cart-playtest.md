# Lemon Lane daily cart playtest

Independent agents played the host simulator as invented beginning readers. Jo, 7, likes animals and
taps impatiently. Pip, 8, recognizes multiplication and likes experimenting. Neither had played a shop
game. Each got the launcher and a request to find and play Lemon Lane, without a walkthrough. Each first
visit used a clean profile. Separate simulator saves prepared through play at the start of the next three
mornings let the players try each lesson independently. They used only touch, waiting and restarts.

Jo played during development. Pip started on the game in 274c0472. After a fix to refresh the teaching
card at midnight, the same 48 captured frames matched byte for byte, including the moving queue and pour.
Final snap SHA-256 `b322cfca468a04c6af03398929cfb11b4cda20476ed89352b63479db21ecdb8f`.
The art is built in. [Cart and Town](cart.png) and [Sugar and recovery](sugar.png) show the native screens.

| Starting point | Choice and response | Evidence |
| --- | --- | --- |
| Five free lemons | Tap a cup, mix, serve Mouse. Try raising and lowering the price. | Pip brought Fox back at four after everyone left at five. Jo chose to sell four cups for two each. |
| A paid receipt | Try another price in What if? and return. | The same guests responded. Both players returned to the original payment. |
| Empty stand | Buy lemons, choose how many and serve another group. | Jo double-tapped Buy with one selected and paid once. Sliding off Buy or Sell cancelled. |
| Free sample | Add sugar, remove it, try again. | Mouse left and came back at the same price. The star marked the sweet cup. |
| Sugar shop | Buy ingredients, sell below cost, then raise the price. | Jo recovered after the first cup. The retest shows the same three waiting animals at the new price. |

## Findings

- **Major, sale feedback.** With four of each ingredient, move sweet from three to two to one.
  The first sequence showed one cup and hid the reason until after selling. It looked like a fall in demand.
  The new offer shows the two-coin cost and the loss first. Sell 1 says three wait. The receipt repeats it.
  A separate visual critic passed the retest through repricing, frames 039–044.
- **Minor, balances.** On the first pass Jo finished with ten, opened Town and saw zero. Cart brought back ten.
  Town now names both balances and the closing button shows Town money. Pip left and reopened with Cart 15
  and Town 0 intact. A purse separates available money from the margin. A red zero covers the painted pile
  when the stand runs out of lemons. The visual retest confirmed both changes.
- **Minor, pacing.** Jo found repeated shopping less interesting by the third morning. Keep purchases explicit
  because the quantity changes how many animals can be served. The reversible sugar experiment drew Jo back.

## Checks and limits

The design risk was that a player could advance by tapping through arithmetic. Pip changed the price to
bring an animal back, and Jo chose a bigger crowd over an extra coin. Both stopped naturally at closing.
Pip bought three lemons, sold two, and initially expected the purse to increase by the margin.
The spare lemon on the stand accounted for the difference. Keep both figures visible so the next purchase
uses the cash actually available. Pip then added and removed sugar, restarted during a pour and returned
to one payment. A later loss prompted a switch to plain drinks. A missed tap, sliding off Buy, a fast double
tap and holding through the animation caused no extra transactions. Neither player hit a dead end.

The scripted [four-day regression](../../tests/playtests/g3_lemon_cart.txt) advances the simulator clock
separately from blind play. The UI audit reported no failures or warnings. The pixel report flagged native
text, controls and icons on mixed screens. Five isolated counter and Mouse views kept the 2x scene grid.
The 128-color backgrounds and cutouts share the existing image buffer.

No children or physical boards took part. The simulator cannot establish touch feel, frame rate on hardware
or interest over successive real dates.
