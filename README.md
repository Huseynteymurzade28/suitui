<p align="center">
  <img src="docs/banner.gif" alt="suitui" width="560">
</p>

<p align="center">
  A terminal UI library for <a href="https://codeberg.org/seal-lang/seal">Seal</a>, written in Seal.
</p>

<p align="center">
  <a href="https://github.com/Huseynteymurzade28/suitui/actions"><img src="https://github.com/Huseynteymurzade28/suitui/actions/workflows/build.yml/badge.svg" alt="build"></a>
</p>

<p align="center">
  <img src="docs/sunset.gif" alt="sunset example" width="560">
</p>

## Try it

```
git clone --recursive https://github.com/Huseynteymurzade28/suitui
cd suitui
make run EX=09
```

<details>
<summary>All examples</summary>

| `EX=` | example |
|---|---|
| `01` | hello box |
| `02` | key viewer |
| `03` | colors and styles |
| `04` | paint |
| `05` | the banner above |
| `06` | walk an `@` around, only changed cells get redrawn |
| `07` | a box that stays centered while you resize the window |
| `08` | border styles |
| `09` | snake |
| `10` | Turkish, CJK and emoji lined up in a table |
| `11` | Label and Box widgets |
| `12` | a scrolling list of seals |
| `13` | rows and columns that follow the window |
| `14` | a seal station, charts and a log laid out with rows and columns |
| `15` | three lists, tab moves between them |
| `16` | seal finder: search as you type, log a sighting with a small form |
| `17` | paint with the mouse: brushes, a palette, seal stamps |
| `18` | seal todo: add, check off, edit and reorder tasks, kept in `~/.seal_todo` |
| `19` | a seal watching the sunset, every cell is two pixels |
| `20` | a ringed planet with a moon, drawn with braille dots |
| `21` | seal fish market: live prices, trades and a sparkline per fish |
| `22` | sealedit: edit a file with seal syntax colors, select, undo, find. `make run EX=22` opens itself |

</details>

## Drawing

```
include "tui"

Tui.init()
Tui.box(2, 1, 30, 5, "hello")
Tui.move(10, 3)
Tui.fg("#ff8fab")
Tui.write("Hello, Seal")
Tui.reset()

key = Tui.readkey()
Tui.quit()
print("you pressed", key)
```

- **Keys** come back as names: `up`, `ctrl+right`, `shift+tab`, `alt+x`, `ç`, `click`, and `resize` when the window changes size.
- **Colors** are names (`"red"`, `"bright_blue"`), 0-255, `"#rrggbb"` or `[r, g, b]`.
- **Borders** are `single`, `rounded`, `double` or `thick`, picked with `Tui.border(name)`.
- **Wide characters** (CJK, emoji) take two cells, `Tui.width(s)` tells how many columns a string needs.
- **Only changed cells** are sent to the terminal on each frame.

<p align="center">
  <img src="docs/snake.gif" alt="snake example" width="560">
</p>

## Widgets

A widget is a map with a `draw(x, y, w, h)` function, it paints itself into the rectangle it is given.

```
list = ListView.new(["one", "two", "three"])
box = Box.new("pick one", list)
box->draw(0, 0, Tui.w, Tui.h)
list->key(Tui.readkey())
```

| widget | |
|---|---|
| `Label` | text, aligned left, center or right |
| `Box` | a border and a title around another widget |
| `ListView` | a scrolling list with a selected item |
| `TextInput` | one line of text with a cursor, scrolls when it gets long |
| `Table` | rows and columns under a header, click a header to sort |
| `Button` | calls a function on enter, space or a click |

<p align="center">
  <img src="docs/list.gif" alt="list example" width="560">
</p>

## Layout

<p align="center">
  <img src="docs/station.gif" alt="station example" width="560">
</p>

`Row` puts widgets side by side, `Col` stacks them. Each part is a widget and a size:
a number of cells, a percentage, or `"fill"` for a share of whatever is left.

```
body = Row.new([[sidebar, 20], [main, "fill"], [preview, "30%"]])
root = Col.new([[header, 3], [body, "fill"], [status, 1]])
root->draw(0, 0, Tui.w, Tui.h)
```

Rows and columns are widgets too, so they nest. `null` in place of a widget leaves the space empty,
`row.gap = 1` puts a cell between the parts.

<p align="center">
  <img src="docs/layout.gif" alt="layout example" width="560">
</p>

## Focus

`Focus` holds the widgets that take keys. Tab and Shift+Tab move between them, every other key goes
to the focused one. A `Box` with `hi` set lights up in that color while its child has focus.

```
focus = Focus.new([seals, snacks, beaches])
focus->key(Tui.readkey())
```

<p align="center">
  <img src="docs/focus.gif" alt="focus example" width="560">
</p>

## Text input

```
search = TextInput.new("type to search")
if search->key(Tui.readkey()) then print(search.text)
```

Left and right, home and end, Ctrl+Left and Ctrl+Right jump over words, Ctrl+W deletes one,
Ctrl+U clears everything before the cursor. `key` returns true when the text or the cursor moved.

<p align="center">
  <img src="docs/finder.gif" alt="seal finder example" width="560">
</p>

For more than one line there is `TextArea`, with a line number gutter and a paint hook that colors each line.
`Syntax.seal` is one for Seal code.

```
edit = TextArea.new("define $hello()\n    print(\"hi\")")
edit.paint = Syntax.seal
edit->draw(0, 0, Tui.w, Tui.h)
```

Enter keeps the indent, Tab and Backspace go a tab stop at a time, Home jumps to the first word of the line.
`edit->text()` gives the text back, `edit.modified` says whether it changed.

<p align="center">
  <img src="docs/editor.gif" alt="sealedit example" width="560">
</p>

Shift with any move key, or dragging the mouse, selects. Ctrl+A selects everything,
Ctrl+X, Ctrl+C and Ctrl+V cut, copy and paste. `edit->selected()` is the selected text.

<p align="center">
  <img src="docs/select.gif" alt="selecting in sealedit" width="560">
</p>

Ctrl+Z undoes and Ctrl+Y redoes. A word typed in one go, or a run of Backspaces, comes back as one step.
`edit.keep` is how many steps are remembered, 200 by default.

<p align="center">
  <img src="docs/undo.gif" alt="undo in sealedit" width="560">
</p>

Set `edit.query` and every match is lit up, `edit->next(1)` and `edit->next(-1)` select the next or previous one,
going around the end of the text. `edit->found()` is `[which, how many]`. Case doesn't matter.
In sealedit Ctrl+F opens the search, Enter and the arrows move between matches, Esc closes it, Ctrl+Q quits.

<p align="center">
  <img src="docs/find.gif" alt="finding in sealedit" width="560">
</p>

A `Palette` is a list of commands you filter by typing. Letters only have to come in order,
so `gte` finds "go to end"; word starts and letters next to each other rank higher. Enter picks one.

```
pal = Palette.new([{ name = "save", keys = "ctrl+s", run = save }])
pal->show()
if pal->key(Tui.readkey()) and pal.chosen != null then pal.chosen.run()
```

`Toasts` are short notes that slide in from the right and leave by themselves:
`toasts->push("saved", "green")`, then `toasts->draw(x, y, w, h)` every frame.
In sealedit Ctrl+P opens the palette, which also switches between four color themes.

<p align="center">
  <img src="docs/palette.gif" alt="command palette in sealedit" width="560">
</p>

## Mouse

```
Tui.track("click")
key = Tui.readkey()
if key == "click" then print(Tui.mouse.x, Tui.mouse.y)
```

Clicks come in as keys too: `click`, `rightclick`, `middleclick`, `release`, `drag`, `wheelup`,
`wheeldown`, with `ctrl+`, `alt+` and `shift+` in front when held. `Tui.mouse` has the position.
`Tui.track("move")` also sends `move` when nothing is pressed, `"off"` stops it.

`Focus` hands clicks to the widget under the pointer and focuses it. Lists select what you click and
scroll with the wheel or by dragging the scrollbar, a text input moves its cursor to the click.

```
save = Button.new("save", define() print("saved"))
focus = Focus.new([list, input, save])
```

<p align="center">
  <img src="docs/canvas.gif" alt="canvas example" width="560">
</p>

## Motion

`Ease` has six curves: `linear`, `quad`, `cubic`, `back`, `elastic` and `bounce`, each takes 0 to 1 and gives back how far along to be.
A `Tween` goes from one value to another in so many frames, `go` sends it somewhere new from wherever it is now.
A `Spring` follows its `target` and overshoots a little, more or less depending on `stiff` and `damp`.

```
slide = Tween.new(0, 30, 20, Ease.back)
while not slide->done()
    x = integer(slide->step())

ball = Spring.new(0, 0.15, 0.85)
ball.target = 40
ball->step()
```

There is no clock in milliseconds, so everything counts frames: call `step` once each time you draw.
The palette and the toasts move this way. `make run EX=23` shows them all.

<p align="center">
  <img src="docs/motion.gif" alt="easing curves and springs" width="560">
</p>

## Pixels

`Pixels` is a grid of colors, two per cell: the top one is drawn with `▀`, the bottom one is its background.
An 80x24 terminal becomes an 80x48 picture. Colors are `"#rrggbb"`, `[r, g, b]` or 0-255, `null` is see-through.

```
p = Pixels.new(Tui.w, Tui.h * 2)
p->set(10, 7, "#ffd66b")
p->fill(null)
p->draw(0, 0, Tui.w, Tui.h)
```

## Dots

`Dots` draws with braille characters, every cell holds 2x4 dots, so an 80x24 terminal becomes 160x96.
Fine enough for lines, curves and wireframes. Each cell has one color, the last dot set in it picks it.

```
d = Dots.new(Tui.w * 2, Tui.h * 4)
d->line(0, 0, 40, 30, "#ffcd6e")
d->set(80, 48, [90, 220, 255])
d->draw(0, 0, Tui.w, Tui.h)
```

<p align="center">
  <img src="docs/planet.gif" alt="planet example" width="560">
</p>

## Charts

`Chart` plots series as lines on a `Dots` canvas, with a value axis on the left and a legend.
Push numbers onto `series.values`, the newest one sits at the right edge.

```
c = Chart.new()
cpu = c->series("cpu", "#ff8fab")
cpu.fill = "#5c2a3e"
cpu.values->push(42)
c->draw(0, 0, Tui.w, Tui.h)
```

`c.min` and `c.max` fix the axis, left `null` they follow what is on screen. A series with `fill`
shades the area under its line, one with no color is only the fill. `c.step` spreads the values
that many dots apart. `Sparkline` is the small one,
a row of `▁▂▃▅▇`:

```
s = Sparkline.new("#5ad8ff")
s.values = cpu.values
s->draw(0, 0, 20, 1)
```

<p align="center">
  <img src="docs/market.gif" alt="fish market example" width="560">
</p>

## A real app

`examples/18_todo.seal` puts it all together in about 200 lines: a text input, a list, a focus ring,
mouse clicks on the checkboxes and a progress bar, saved to `~/.seal_todo` (or `$TODO_FILE`) after every change.
`list.paint` styles a single row, here it greys out and strikes through what's done:

```
list.paint = define(self, at)
    if TASKS[at].done then Tui.attr("strike")
```

<p align="center">
  <img src="docs/todo.gif" alt="todo example" width="560">
</p>

## sealtop

A small htop, the first real program built on suitui. Everything it shows is read from `/proc`.
Up and down walk the process list, `P` `M` `T` `N` `U` sort by cpu, memory, time, pid or user,
clicking a column header sorts by it, `p` shows the full command line. `/` filters by command,
user or pid as you type, `F9` asks which signal to send to the selected process. `t` turns the
list into a tree of who started whom, `space` folds a branch.

```
make top
```

<p align="center">
  <img src="docs/sealtop.gif" alt="sealtop" width="560">
</p>

<p align="center">
  <img src="docs/tree.gif" alt="sealtop tree view" width="560">
</p>

## sealfm

A two pane file manager. Folders come first, every file gets an icon and a color by its kind,
the bottom line shows the mode, size and date of what is selected. Enter or right goes into a folder,
Backspace or left goes back up with the folder you came from still selected, Tab switches pane,
`.` shows hidden files, `~` goes home.

```
make fm
```

<p align="center">
  <img src="docs/sealfm.gif" alt="sealfm" width="560">
</p>

## How it's built

Everything is Seal except `termio.so`, a small C module for what Seal can't do on its own yet:
raw mode, reading a byte with a timeout and the terminal size. The
[upstream](https://github.com/Huseynteymurzade28/suitui/labels/upstream) issues track what Seal
would need for that module to go away.

Early, changes every day. The plan lives in the
[roadmap](https://github.com/Huseynteymurzade28/suitui/labels/roadmap) issues.
