#include "Infinity_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <map>

<<<<<<< HEAD
//==================== Infinity_Game_Board ====================
=======
// ==================== Infinity_Game (Board) ====================

>>>>>>> 2795c9b (Implement Infinity Tic-Tac-Toe Minimax AI)
Infinity_Game::Infinity_Game()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool Infinity_Game::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    number_positions[n_moves] = std::make_pair(x, y);

    bgf::Player<char> current_player("temp", sym, bgf::PlayerType::HUMAN);
    remove_oldest_mark(n_moves, current_player);

    return true;
}

bool Infinity_Game::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;

    auto it = number_positions.find(n_moves);
    if (it != number_positions.end()) {
        number_positions.erase(it);
    }
    --n_moves;
    return true;
}

bool Infinity_Game::remove_oldest_mark(int n_moves, const bgf::Player<char>& player) {
    if (!number_positions.empty()) {
        oldest_mark = number_positions.begin()->first;
    }
    if (n_moves >= 6 && !check_game_over(player)) {
        auto it = number_positions.find(oldest_mark);
        if (it != number_positions.end()) {
            int x = it->second.first;
            int y = it->second.second;
            board[x][y] = BLANK;
            number_positions.erase(it);
            return true;
        }
    }
    return false;
}

bool Infinity_Game::check_game_over(const bgf::Player<char>& player) const {
    return is_win(player);
}

bool Infinity_Game::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool Infinity_Game::is_lose(const bgf::Player<char>& player) const {
    return false;
}

bool Infinity_Game::is_draw(const bgf::Player<char>& player) const {
    return false;
}

std::unique_ptr<bgf::Board<char>> Infinity_Game::clone() const {
    return std::make_unique<Infinity_Game>(*this);
}

std::vector<bgf::Move<char>> Infinity_Game::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - number_positions.size());

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
} 

// ==================== InfinityMinimaxPlayer ====================

InfinityMinimaxPlayer::InfinityMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char InfinityMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int InfinityMinimaxPlayer::minimax(const bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;
    if (depth >= MAX_DEPTH) return 0;

    char current_sym = is_maximizing ? this->symbol : opponent_symbol();
    auto moves = sim_board.get_valid_moves(current_sym);

    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            auto next_board = sim_board.clone();
            next_board->update_board(move);

            best_score = std::max(best_score, minimax(*next_board, depth + 1, alpha, beta, false));
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            auto next_board = sim_board.clone();
            next_board->update_board(move);

            best_score = std::min(best_score, minimax(*next_board, depth + 1, alpha, beta, true));
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> InfinityMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    auto candidates = board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates[0];

    for (const auto& move : candidates) {
        auto next_board = board->clone();
        next_board->update_board(move);

        int score = minimax(*next_board, 0,
                            std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(),
                            false);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
} 