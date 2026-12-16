# BST Encoder, Decoder & Smart Dictionary

A C++17 DSA project with a browser interface. The existing algorithms and application features are retained; the repository is organized into clearer source, header, test, documentation, and web folders.

## Project layout

```text
BST_Encoder/
├── include/          C++ header files and public class declarations
├── src/              C++ implementations and CLI/web entry points
├── tests/            Automated DSA and feature tests
├── web/              Browser UI (HTML, CSS, JavaScript)
├── docs/             Detailed project guide and notes
├── mappings.txt      Saved character-to-symbol mappings
├── dictionary_backup.txt  Saved dictionary data (created at runtime)
├── Makefile          Build and test commands
└── README.md         This quick-start guide
```

## Build

Build both applications:

```bash
make
```

Build and run tests:

```bash
make test
```

Clean generated executables:

```bash
make clean
```

## Run

Console application:

```bash
./bst_encoder
```

Browser application (run from this project folder):

```bash
./bst_web
```

Then visit **http://localhost:8080**. To use another port, run `./bst_web 9000`.

On Windows with MinGW, use `mingw32-make` if `make` is not available. The web server links Winsock automatically through the Makefile.

## Important

Run `bst_web` with the project root as its working directory so it can find `web/index.html`, `web/dict.js`, `mappings.txt`, and the dictionary backup file. The C++ source code is under `src/`; header files are under `include/`.
