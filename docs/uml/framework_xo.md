# Task 1 – Framework & XO Design

> Mermaid diagrams: GitHub renders them natively. In VS Code install **"Markdown Preview Mermaid Support"** then `Ctrl+Shift+V`.

## 1. Framework class diagram (`BoardGame_Framework.h`, namespace `bgf`)

```mermaid
classDiagram
    direction TB

    class PlayerType {
        <<enumeration>>
        HUMAN
        RANDOM
        AI
    }
    class GameStatus {
        <<enumeration>>
        IN_PROGRESS
        WIN
        LOSE
        DRAW
    }

    class Move~T~ {
        #int x
        #int y
        #T symbol
        #optional~pair~int,int~~ origin
        +get_x() int
        +get_y() int
        +get_symbol() T
        +get_origin() optional
        +get_from_x() optional~int~
        +get_from_y() optional~int~
        +has_origin() bool
    }

    class Board~T~ {
        <<abstract>>
        #int rows
        #int columns
        #vector~vector~T~~ board
        #int n_moves
        +update_board(Move) bool*
        +is_win(Player) bool*
        +is_draw(Player) bool*
        +is_lose(Player) bool
        +game_is_over(Player) bool
        +undo_move(Move) bool
        +clone() unique_ptr~Board~
        +get_valid_moves(T symbol) vector~Move~
        +get_display_matrix() vector~vector~T~~
        +get_board_matrix() matrix
        +get_rows() int
        +get_columns() int
        +get_n_moves() int
        +get_cell(x, y) T
        +in_bounds(x, y) bool
    }

    class Player~T~ {
        #string name
        #T symbol
        #PlayerType type
        #const Board* boardPtr
        +get_name() string
        +get_symbol() T
        +get_type() PlayerType
        +set_board_ptr(Board*) void
        +get_board_ptr() Board*
        +choose_move() optional~Move~
    }

    class RandomPlayer~T~ {
        -mt19937 rng
        +choose_move() optional~Move~
    }

    class UI~T~ {
        <<interface>>
        +display_message(string)*
        +display_board_matrix(matrix)*
        +setup_players() array~shared_ptr~Player~,2~*
        +get_human_move(Player) optional~Move~*
    }

    class ConsoleUI~T~ {
        #int cell_width
        #prompt_player_name(label) string
        #prompt_player_type(label) PlayerType
        +display_message(string)
        +display_board_matrix(matrix)
    }

    class GameEngine~T~ {
        <<do not inherit>>
        -shared_ptr~Board~ boardPtr
        -array~shared_ptr~Player~,2~ players
        -shared_ptr~UI~ ui
        -int current_turn
        -GameStatus status
        -string status_message
        +get_board() Board
        +get_current_player() Player
        +get_status() GameStatus
        +get_status_message() string
        +submit_move(Move) bool
        +step_ai() bool
        +run() void
    }

    Player <|-- RandomPlayer : inherits
    UI <|-- ConsoleUI : inherits

    GameEngine o-- Board : owns (shared_ptr)
    GameEngine o-- "2" Player : holds (shared_ptr)
    GameEngine o-- UI : optional (nullptr in GUI)
    GameEngine ..> GameStatus : uses
    Player --> Board : boardPtr (non-owning, read-only)
    Player --> PlayerType
    Board ..> Move : receives
    Board ..> Player : is_win(player)
    Player ..> Move : choose_move() returns
    UI ..> Move : get_human_move() returns
```

## 2. XO game extending the framework

```mermaid
classDiagram
    direction TB

    class Board~char~ { <<abstract>> }
    class Player~char~
    class ConsoleUI~char~
    class RandomPlayer~char~

    class XOBoard {
        -char BLANK = ' '
        +XOBoard()
        +update_board(Move) bool
        +undo_move(Move) bool
        +is_win(Player) bool
        +is_draw(Player) bool
        +clone() unique_ptr~Board~
        +get_valid_moves(char) vector~Move~
    }

    class XOMinimaxPlayer {
        -opponent_symbol() char
        -minimax(Board, depth, isMax) int
        +choose_move() optional~Move~
    }

    class XOConsoleUI {
        +XOConsoleUI()
        +setup_players() array
        +get_human_move(Player) optional~Move~
    }

    Board~char~ <|-- XOBoard : T = char
    Player~char~ <|-- XOMinimaxPlayer : T = char
    ConsoleUI~char~ <|-- XOConsoleUI : T = char
    Player~char~ <|-- RandomPlayer~char~

    XOConsoleUI ..> XOMinimaxPlayer : creates (Smart AI)
    XOConsoleUI ..> RandomPlayer~char~ : creates (Random)
    XOMinimaxPlayer ..> XOBoard : clone() + simulate
```

## 3. Sequence – Console mode (`main.cpp`)

```mermaid
sequenceDiagram
    participant M as main.cpp
    participant U as XOConsoleUI
    participant E as GameEngine~char~
    participant P as Player (active)
    participant B as XOBoard

    M->>U: setup_players()
    U-->>M: array of 2 players
    M->>E: GameEngine(board, players, ui)
    E->>P: set_board_ptr(board)
    M->>E: run()
    loop while status == IN_PROGRESS
        alt HUMAN
            E->>U: get_human_move(player)
        else RANDOM / AI
            E->>P: choose_move()
            P->>B: get_valid_moves() / clone()
        end
        E->>B: update_board(move)
        E->>B: is_win / is_lose / is_draw
        E->>U: display_board_matrix(get_display_matrix())
    end
    E->>U: display_message(status_message)
```

## 4. Sequence – GUI mode (`XO_Windows.cpp`)

```mermaid
sequenceDiagram
    participant W as WindowProc (button click)
    participant E as GameEngine~char~
    participant B as XOBoard
    participant A as XOMinimaxPlayer

    W->>E: submit_move(Move(row, col, symbol))
    E->>B: update_board(move) + win/draw check
    E-->>W: true
    W->>E: step_ai()
    alt current player is AI
        E->>A: choose_move()
        A->>B: clone() + minimax
        E->>B: submit_move(best)
    end
    W->>W: UpdateScreen() using get_display_matrix()
```

## 5. Written explanation (for the report)

**Design idea.** The framework separates four responsibilities: *rules* (`Board<T>`), *decisions* (`Player<T>`), *presentation/input* (`UI<T>`), and *turn control* (`GameEngine<T>`). `Move<T>` is a small value object passed between them. All are class templates on the cell type `T`, so the same engine works for `char` boards (XO), `int` boards (Numerical), etc.

**How XO extends it (Open/Closed Principle).** No line of `BoardGame_Framework.h` is changed:
- `XOBoard` inherits `Board<char>` and implements the three mandatory methods (`update_board`, `is_win`, `is_draw`) plus the optional `undo_move`, `clone`, `get_valid_moves` so both `RandomPlayer` and Minimax work.
- `XOMinimaxPlayer` inherits `Player<char>` and overrides `choose_move()`. It uses only the board interface: `clone()` to get a private copy, then `get_valid_moves` / `update_board` / `undo_move` to search. No console I/O inside it.
- `XOConsoleUI` inherits `ConsoleUI<char>`, reuses the grid printing and prompts, and implements `setup_players()` and `get_human_move()`.

**Two front-ends, one game logic.**
- *Console version:* `main.cpp` builds `XOConsoleUI`, `XOBoard` and the players, then calls `GameEngine::run()` (blocking loop).
- *GUI version:* `XO_Windows.cpp` passes `nullptr` as UI and drives the same engine with `submit_move()` on each button click, then `step_ai()` for the computer reply. Board, AI and engine are unchanged.

**OOP principles ("A PIE").** Abstraction: `Board`, `UI` abstract interfaces. Polymorphism: `GameEngine` calls `choose_move()` / `update_board()` virtually on any game. Inheritance: `XOBoard`, `XOMinimaxPlayer`, `XOConsoleUI`, `RandomPlayer`. Encapsulation: board state is `protected`, exposed only via getters.
