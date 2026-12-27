# Lemon Lane

An otter's lemonade cart grows into a shop by the sea. Players choose a location and one price for a whole crowd,
see which guests can buy, and can reconsider before pouring. The table attracts readers at the park. The press
can serve the ferry crowd. Neither is a permanent fork.

- A complete sale is one decision. Back before the receipt can change it. After settlement the receipt is read-only.
  Keep inventory and cash together. Supplies come from each sale, fruit is prepaid and a sign costs two even if
  nobody buys. The `Why?` comparison uses the same visitors, with no second sale.
- Store `lemon` in nvs2. The order of saved steps, places, gear, stamp bits, tints and story choices is permanent.
  A branch is a binary tree index. Page labels and menu navigation may change independently.
- No calendar rewards or spoilage. A story outcome adds one stamp to a collection. Rereading and changing
  neighbors are free. Stamps decorate the counter and never affect prices.
- Illustrations use a shared 128-color palette at 240 square, doubled on the glass. Native controls, type and
  the moving cups and coins are drawn separately. Prepare a scene on entry, release it on exit.
- See `docs/lemon-lane/design.md` for the choices and the asset workflow.
