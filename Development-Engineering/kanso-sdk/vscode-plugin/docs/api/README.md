# API pages

One file for each class: `docs/api/<kit>/<Class>.md`. The pages are for people who
write applications, and the extension shows them on hover. Haiku's own API
documentation covers 174 of 286 classes, and lane D0 brings it in. The pages here
are for the classes and methods it does not cover. `queue.json` lists them.

`interface/BWindowStack.md` is the example. Read it beside
`src/kanso/kits/interface/WindowStack.cpp` before you write your first page.

## How to write one

1. **Read the implementation, not only the header.** Then write. The name of a
   method is not a source.
2. **Read both sides.** When a method sends a message, open the code in the server
   that answers. The first draft of the example said `AddWindowAt()` returns the
   server's error. The server sends it, and the method throws it away.
3. **Say what a caller needs**: what it does, each parameter that is not obvious,
   what it returns and when, who owns what it is given and what it returns, whether
   the looper has to be locked, whether it blocks, and what goes wrong.
4. **Do not know? Say so**: `Unknown: whether it may be called before Run().` Words
   such as "probably" and "seems to" fail the check.
5. **Your own words.** Do not copy Haiku's website or the Be Book. The Be Book is
   not free to copy.
6. Found a bug? Describe what the code does today, and write the bug up in
   `docs/findings/`. Do not document what it should do.

## Form

````markdown
# BSlider

- Header: `<Slider.h>`
- Kit: interface
- Commit: <40 digits of the Kanso OS commit you read>

What it is for, in two or three sentences. An example, if it is not obvious.

## Methods

### SetBarColor

```cpp
virtual void SetBarColor(rgb_color color);
```

What it does.

Source: `src/kanso/kits/interface/Slider.cpp:700`
````

- Constructors are under `### Constructor`, all overloads in one block.
- Every overload of a method is in its section.
- Methods that only override one of a base class and do nothing a caller has to
  know go under `### Overrides`, as ``- `Draw`: draws the bar and the thumb.``
  with one `Source:` line for the section.
- A class with a list of names in `queue.json` needs only those methods. For
  `"all"` it needs every public and protected one.

## Check

```sh
node scripts/api-docs.js check --os ~/kanso-wt/main BSlider
```

It compares names and signatures with the headers and opens each source line. It
cannot tell whether a sentence is true. That is your work, and the audit's.
