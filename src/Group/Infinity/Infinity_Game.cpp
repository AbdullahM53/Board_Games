#include "Infinity_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <map>


// ==================== Infinity_Game (Board) ====================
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
    if (number_positions.size() > MAX_MARKS && !has_line(sym)) remove_oldest_mark();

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

void Infinity_Game::remove_oldest_mark() {
    if (number_positions.empty()) return;
    auto it = number_positions.begin();
    board[it->second.first][it->second.second] = BLANK;
    number_positions.erase(it);
}

bool Infinity_Game::has_line(char s) const {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s))
            return true;
    }
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool Infinity_Game::is_win(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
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


// ==================== InfinityConsoleUI ====================

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<InfinityMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    int x, y;
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}