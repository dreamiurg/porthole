# Pets Club: Pinocchio's slips, played again

An agent acted a child on the simulator. This is not a study with children or a test on a board.

- **Persona:** Oki (invented), 9, a strong reader who notices when a story contradicts itself, ordinary finger precision.
- **Brief:** read all four parts of Pinocchio in a row, look at every picture, answer each question from what you read; also
  answer one wrong, go back a page, leave to the shelf once.
- **Fixture:** [start.txt](start.txt), a new profile at reading level 9 that ends on the shelf with Pinocchio in the middle.
  After it, only taps and waits: `tap 80 132` opens a part, `tap 120 128` turns a page after an 11 s wait.
- **Final simulator:** sha256 `9d54bdae67710097ad27b38e978cf3d1c013ccd03cdfbbd1f2ff38e060efc5a2`. The last wording change (below) came after the replay and was checked on its screen.

## Result: ready

Every page follows from the one before, the picture of the white house comes right after the page that tells of it, and each
question has one answer the text supports. A wrong answer is shown kindly and still offers "Next part".

| Finding | Outcome |
| --- | --- |
| Major: part 4 has Pinocchio swim out after Geppetto, who then "had waited two whole years" | Fixed: Geppetto sailed out "long ago". Resolved in the replay |
| Minor: part 1's question, answered "He was hungry", missed the point of its page | Fixed: "He was unkind". Resolved in the replay |
| Nit: "Long ago, he learned, Geppetto..." can be misread | Fixed: "He learned that, long ago, Geppetto..." |
| Minor: leaving a book loses the page | Open in #568, needs a design |
| Minor: Pinocchio's look and nose vary between pictures, and the bench picture shows feet before they are carved | Kept: a redraw of the whole book, not of one page |
| Minor: part 2 does not say what Fire-Eater's wood is for | Left as it is: the story still reads clearly |
| Minor: a tap on a picture makes a heart and does not turn the page | Kept: the arrow is the way on |

![The changed pages and questions](pr.png)
