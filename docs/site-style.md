---
class: gated
---

# The look of the guide

For anyone who changes how the guide looks, or the pages that `groovespec page` writes. The model is the guide of
[Poly](https://github.com/JimAKennedy/poly), so that a reader who knows one finds their way in the other: modern, plain and academic.

The colours are in `web/site/src/colours.css`, and everything else in `web/site/src/style.css`. A change to either changes this page, or says why not.

## Colours

Each has a value for light and one for dark. The names are the ones in the stylesheet.

| Name | For | Light | Dark |
|---|---|---|---|
| `paper` | The page | `#f7f6f2` | `#1a1916` |
| `raised` | Code in the text, and the box round a live spec | `#f0edea` | `#252320` |
| `field` | What can be typed in, and buttons | `#fdfcfa` | `#141210` |
| `line` | Rules and borders | `#d8d6d3` | `#3a3836` |
| `ink` | Text, and an ordinary hit | `#28251d` | `#e0ddd8` |
| `quiet` | Text that matters less, rests, and the borders of buttons | `#5a5957` | `#a5a29e` |
| `accent` | Links, the button to press, where the reader is, and an accented hit | `#01696f` | `#4dbcc2` |
| `heading` | Headings | `#0c4e54` | `#a9e0e3` |
| `tint` | The notice, and the entry that a citation led to | `#ebf4f4` | `#0c3b40` |
| `shade` | How dense a lane is, on the page of a spec | `#b5d5d6` | `#17555c` |
| `number` | Numbers in a spec | `#8a5300` | `#e3b04b` |
| `good` | Strings in a spec, and a right answer | `#2f6b34` | `#8fd3a0` |
| `bad` | A mistake, and the line that moves while a piece plays | `#a5281b` | `#ff9d94` |

- **Nothing is told by colour alone.** An accent is taller, a rest is a dot, a muted lane is hollow, and a mistake is underlined and put in words.
- **Text has a contrast of at least 4.5 to 1** with what is behind it. A test checks every page in both schemes.
- **In print** the light values are used.

## Type

| Face | For |
|---|---|
| Source Serif 4 | Text and headings |
| Inter | The bar, the menus, the notice, tables, buttons and the grid |
| JetBrains Mono | Specs and code |

The site serves the three itself, and asks no other site for a font. A page whose fonts do not come is set in a serif, a sans and a fixed-width face of the reader's machine.

| | Wide window | Phone |
|---|---|---|
| Title | 38 px | 31 px |
| Second level | 31 px | 25 px |
| Third level | 25 px | 20 px |
| Text | 17 px | 17 px |

A column of text is at most 45 rem wide.

## The page of a spec

What `groovespec page` writes has the same colours, in light and in dark, from the same names. A test compares them with `colours.css`. It is one file that
asks for nothing, so its fonts are those of the reader's machine: Charter, Georgia or another serif for text and headings, and the
system's sans for lanes, labels and tables. In print it is black and grey on white.

What `groovespec roll` writes has those colours too, and eight more that tell lanes apart. Those are in `tools/groovespec/roll_page.cpp`, for light and for dark. They come in
a fixed order, in which each can be told from the next with the common kinds of colour blindness. Some are faint on a light page, so a lane is also known by its name, its row and the table.

## Where it differs from Poly's guide

- **Lighter greys and the amber are darker here,** or are not used for text. On Poly's paper they are under the contrast that we ask for.
- **Third-level headings are in the serif,** in the colour of the others. Poly sets them in Inter.
- **The live specs are light on a light page.** Poly's code is dark on both.
- **Without JavaScript** a page follows the light or dark of the reader's system.

The values of the colours and the names of the fonts are all that is taken from Poly. Its stylesheet and components are under the GPL, and are not to be copied here.

## Changing it

1. Change a colour in `colours.css`, in the table above, and in `tools/groovespec/page.cpp` and `tools/groovespec/roll_page.cpp` if they have it.
2. Run `python3 tools/check_guide.py --serve` and look at a chapter, the empty page and the references, in light, in dark and in a narrow window.
3. Run `python3 tools/check_guide.py`. It checks the contrast, the faces and the sizes.
