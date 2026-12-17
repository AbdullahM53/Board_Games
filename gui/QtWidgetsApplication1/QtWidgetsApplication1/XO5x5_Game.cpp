#include "XO5x5_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== XO5x5Board ====================

XO5x5Board::XO5x5Board()
    : bgf::Board<char>(5, 5, BLANK) {
}

int XO5x5Board::count_three_in_a_row(char sym) const {
    int count = 0;

    // Horizontal (5 rows x 3 windows)
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c <= 2; ++c) {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym) {
                ++count;
            }
        }
    }

    // Vertical (3 windows x 5 cols)
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym) {
                ++count;
            }
        }
    }

    // Main diagonals (\)
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c <= 2; ++c) {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym) {
                ++count;
            }
        }
    }

    // Anti-diagonals (/)
    for (int r = 0; r <= 2; ++r) {
        for (int c = 2; c < 5; ++c) {
            if (board[r][c] == sym && board[r + 1][c - 1] == sym && board[r + 2][c - 2] == sym) {
                ++count;
            }
        }
    }

    return count;
}

bool XO5x5Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 24) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool XO5x5Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool XO5x5Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_three_in_a_row(me) > count_three_in_a_row(opp);
}

bool XO5x5Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_three_in_a_row(me) < count_three_in_a_row(opp);
}

bool XO5x5Board::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_three_in_a_row(me) == count_three_in_a_row(opp);
}

std::unique_ptr<bgf::Board<char>> XO5x5Board::clone() const {
    return std::make_unique<XO5x5Board>(*this);
}

std::vector<bgf::Move<char>> XO5x5Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;

    moves.reserve(25 - n_moves);

    // Center-first ordering for stronger Alpha-Beta pruning
    static const std::vector<std::pair<int, int>> order = {
        {2, 2},
        {1, 1}, {1, 2}, {1, 3}, {2, 1}, {2, 3}, {3, 1}, {3, 2}, {3, 3},
        {0, 2}, {4, 2}, {2, 0}, {2, 4},
        {0, 1}, {0, 3}, {4, 1}, {4, 3}, {1, 0}, {3, 0}, {1, 4}, {3, 4},
        {0, 0}, {0, 4}, {4, 0}, {4, 4}
    };

    for (const auto& [r, c] : order) {
        if (board[r][c] == BLANK) {
            moves.emplace_back(r, c, symbol);
        }
    }
    return moves;
}

// ==================== XO5x5AIPlayer ====================

XO5x5AIPlayer::XO5x5AIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char XO5x5AIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int XO5x5AIPlayer::evaluate(const XO5x5Board& sim_board) const {
    int my_seqs = sim_board.count_three_in_a_row(this->symbol);
    int opp_seqs = sim_board.count_three_in_a_row(opponent_symbol());

    // Primary objective: maximize sequence difference
    int score = (my_seqs - opp_seqs) * 100;

    // Slight positional bonus for center squares
    for (int r = 1; r <= 3; ++r) {
        for (int c = 1; c <= 3; ++c) {
            char cell = sim_board.get_cell(r, c);
            if (cell == this->symbol) score += 3;
            else if (cell == opponent_symbol()) score -= 3;
        }
    }

    return score;
}

int XO5x5AIPlayer::alphabeta(XO5x5Board& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (sim_board.get_n_moves() >= 24 || depth >= 3) {
        return evaluate(sim_board);
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best = std::max(best, alphabeta(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = std::min(best, alphabeta(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> XO5x5AIPlayer::choose_move() {
    const bgf::Board<char>* base_board = this->get_board_ptr();
    if (!base_board) return std::nullopt;

    auto cloned = base_board->clone();
    auto* sim_board = dynamic_cast<XO5x5Board*>(cloned.get());
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = alphabeta(*sim_board, 0, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== XO5x5ConsoleUI ====================

XO5x5ConsoleUI::XO5x5ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO5x5ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<XO5x5AIPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> XO5x5ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* board = dynamic_cast<const XO5x5Board*>(player.get_board_ptr());
    if (board) {
        std::cout << "Current 3-in-a-row score -> X: " << board->count_three_in_a_row('X')
                  << " | O: " << board->count_three_in_a_row('O')
                  << " (Moves: " << board->get_n_moves() << "/24)\n";
    }

    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}