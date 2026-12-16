# BST Symbol Encoder and Decoder

Available as a console program **and** as a web interface (same BST code behind both).

| File | Purpose |
|------|---------|
| `Node.h` | Tree node (key, value, left, right) |
| `BST.h` / `BST.cpp` | Binary Search Tree (insert, search, delete, traversals) |
| `EncoderDecoder.h` / `.cpp` | Encode/decode logic using two BSTs |
| `Performance.h` / `.cpp` | Encoding benchmark |
| `InputUtils.h` / `.cpp` | Safe console input helpers |
| `main.cpp` | Console menu and entry point |
| `web_main.cpp` | **Web server** (plain sockets, no dependencies) + JSON API |
| `web/index.html` | **Web GUI** (HTML/CSS/JS in one file) |
| `Makefile` | Builds both programs |

## Build
    make                   (builds bst_encoder and bst_web)

Without make:

    g++ -std=c++17 main.cpp ExtraMenu.cpp InputUtils.cpp BST.cpp EncoderDecoder.cpp Performance.cpp UndoRedo.cpp MessageHistory.cpp CircularQueue.cpp Frequency.cpp AVLTree.cpp -o bst_encoder
    g++ -std=c++17 web_main.cpp BST.cpp EncoderDecoder.cpp Performance.cpp UndoRedo.cpp MessageHistory.cpp CircularQueue.cpp Frequency.cpp AVLTree.cpp -o bst_web          (Linux/macOS)
    g++ -std=c++17 web_main.cpp BST.cpp EncoderDecoder.cpp Performance.cpp UndoRedo.cpp MessageHistory.cpp CircularQueue.cpp Frequency.cpp AVLTree.cpp -o bst_web -lws2_32 (Windows/MinGW)

## Run
Console:

    ./bst_encoder

Web GUI (run from the project folder so it finds `web/index.html`):

    ./bst_web              (Windows: bst_web.exe)
    ./bst_web 9000         (optional: custom port)

then open http://localhost:8080 in your browser. The server only listens on
your own machine (127.0.0.1). Stop it with Ctrl+C.

In Visual Studio: add `web_main.cpp` (instead of `main.cpp` and `InputUtils.cpp`)
plus the other .cpp files to a project. Winsock is linked automatically.
Run it with the project folder as the working directory.

## Web GUI
A modern, fully responsive single-page app (phone, tablet, desktop) with a sidebar menu
(slide-out drawer on small screens). Pages:

- **Translator** - type a simple sentence on the left and get the coded form on the right;
  paste coded symbols into the right box and get the sentence back on the left. Converts live
  while typing. "Watch it in the tree" animates every character travelling through the BST.
  If there are no mappings yet, "Quick setup" creates a full set in one click.
- **Mappings** - insert, search (by original or encoded symbol) and delete, with the search
  path animated in the tree; table of all mappings.
- **Tree view** - original/encoded tree, statistics (nodes, height, best possible height,
  balanced?, min/max), Balance tree button, traversals with playback.
- **Auto-generate** - A-Z, a-z, 0-9, space, punctuation; random or shifted symbols; seed.
- **Save & load** - autosave to `mappings.txt` (reloaded on next start), manual save/load,
  export/import file.
- **Performance** - benchmark with animated bars.
- **Settings** - theme (system/light/dark), animations and speed, live conversion, unknown
  characters (keep/skip/error), autosave, tree labels, confirmations.

All logic (BST, search paths, statistics, balancing, generation, save/load, conversion) is C++
in `BST.cpp` and `EncoderDecoder.cpp`; `web_main.cpp` only exposes it over HTTP and
`web/index.html` draws it.

## Mapping file format (`mappings.txt`)
One mapping per line as two ASCII codes; anything after `#` is a comment.

    65 33    # A -> !

## Added data structures
| File | Structure | How it works |
|------|-----------|--------------|
| `UndoRedo` | Two linked stacks | Each mapping change pushes the earlier state; undo/redo move states between stacks |
| `MessageHistory` | Doubly linked list | A cursor moves previous/next; the selected record can be deleted |
| `CircularQueue` | Circular array (10) | Messages are encoded first in, first out |
| `Frequency` | Array of 256 counts | One slot per byte value |
| `AVLTree` | AVL tree | Built from the BST's mappings only to compare searches |

Tests: `g++ -std=c++17 -g -fsanitize=address,undefined tests.cpp BST.cpp EncoderDecoder.cpp UndoRedo.cpp MessageHistory.cpp CircularQueue.cpp Frequency.cpp AVLTree.cpp -o tests && ./tests`
