Bluecheese Smart Chessboard Client
==================================

bluecheese is an unofficial client for the ChessUp smart chessboard.

Supported Platforms: Windows 10 22H2, Windows 11, MacOS 13, MacOS 14, Ubuntu 22.04, Ubuntu 24.04.

Building
--------

Requirements: Qt SDK 6.6, Qt Connectivity, cmake 3.21, a C++20 compiler, ludicrai (for the built-in AI)

Optional: Stockfish 16

Ubuntu packages: libglx-dev libgl1-mesa-dev

    cmake -DDEFAULT_STOCKFISH_PATH=<path to stockfish executable> .
    cmake --build .
    cmake --install . --prefix=<directory to install to>

Set `DEFAULT_STOCKFISH_PATH` to `none` if you do not have Stockfish. The ludicrai repository is expected to be next to this one, or in a directory called `ludicrai` inside it. Otherwise add `-DLUDICRAI_DIR=<path to ludicrai>`.

Desktop
-------

Run `bluecheese-gui` to start the desktop GUI app.

Play against another human player (over the board, or in the app) or an AI. Choose your assistance level 1-6.

There are two AI engines: Stockfish and a simpler built-in one. Stockfish is selected the first time that you run the app if it is available. You can change the engine in the *New Game* dialog.

*Edit mode* allows you to fix the piece positions when they don't match the physical board.

Online play is not supported.

Command Line
------------

Show addresses of available boards:

    bluecheese --discover

Print a new FEN string after every move:

    bluecheese --address ADDRESS --listen

Send a FEN string to the board:

    bluecheese --address ADDRESS --sendfen FEN

Get a FEN string from the board:

    bluecheese --address ADDRESS --getfen
