Interactive C++ Chess Game (CLI)

A robust, fully interactive Chess engine built in C++ that runs directly in your terminal. This project demonstrates advanced Object-Oriented Design principles and classic Design Patterns to handle complex game logic, state management, and user interaction.

🎮 Features

Complete Chess Ruleset: Fully implements standard moves, including special rules like Castling, En Passant, and Pawn Promotion (auto-promotes to Queen).

Interactive Gameplay: Play a full 2-player game via the command line with input validation.

Undo/Redo System: Unlimited move history allowing players to undo blunders, powered by the Command Pattern.

Game State Detection: Automatically detects and announces Check, Checkmate, Stalemate, and Resignation.

Cross-Platform Compatibility: Features a reliable ASCII-based rendering system (e.g., WK for White King, Bp for Black Pawn) that ensures the board looks correct on Windows (CMD/PowerShell), Linux, and macOS terminals without encoding errors.

🏗️ Technical Design

This project is built to demonstrate clean software architecture using several key Design Patterns:

Command Pattern (MoveCommand): Encapsulates every move as an object. This isolates the logic for executing and reversing moves, enabling the robust Undo/Redo functionality.

Observer Pattern (GameObserver): Decouples the game logic (Match) from the user interface (ConsoleObserver). The board logic doesn't "know" about the console; it simply broadcasts updates.

Factory Pattern (PieceFactory): Centralizes the creation of chess pieces, making the code cleaner and easier to extend.

Singleton Pattern (GameManager): Ensures a single point of control for managing active game sessions.

🚀 Getting Started

Prerequisites

You need a C++ compiler installed on your system (e.g., G++, Clang, or MSVC) that supports C++17 or later.

Installation & Compilation

Clone the repository:

git clone [https://github.com/your-username/interactive-chess-cpp.git](https://github.com/your-username/interactive-chess-cpp.git)
cd interactive-chess-cpp


Compile the source code:

Using G++ (Linux/Mac/Windows MinGW):

g++ -std=c++17 Interactive_Chess_Game.cpp -o chess


Using MSVC (Windows Visual Studio Developer Command Prompt):

cl /EHsc /std:c++17 Interactive_Chess_Game.cpp


Run the game:

Windows: chess.exe or .\chess.exe

Linux/Mac: ./chess

🕹️ How to Play

Start the application.

Enter names for the White and Black players.

Making Moves: Enter moves using standard algebraic notation for the start and end squares (e.g., e2e4).

To move a piece from e2 to e4, type: e2e4

To capture a piece on d5 with a pawn on e4, type: e4d5

Commands:

undo - Revert the last move.

resign - Forfeit the current game.

quit - Exit the application.

Board Legend

The board uses 2-character codes to represent pieces:

First Letter (Color): W = White, B = Black

Second Letter (Piece):

K = King

Q = Queen

R = Rook

B = Bishop

N = Knight

P = Pawn

Example: WN is a White Knight.

📸 Example Output

====================================
           C++ CLI CHESS            
====================================
  +---+---+---+---+---+---+---+---+
8 | BR| BN| BB| BQ| BK| BB| BN| BR| 8
  +---+---+---+---+---+---+---+---+
7 | BP| BP| BP| BP| BP| BP| BP| BP| 7
  +---+---+---+---+---+---+---+---+
...
2 | WP| WP| WP| WP| WP| WP| WP| WP| 2
  +---+---+---+---+---+---+---+---+
1 | WR| WN| WB| WQ| WK| WB| WN| WR| 1
  +---+---+---+---+---+---+---+---+
    a   b   c   d   e   f   g   h  

White's turn (Player1):
Enter move (e.g., e2e4), 'undo', 'resign', or 'quit': 


📄 License

This project is open-source and available under the MIT License.