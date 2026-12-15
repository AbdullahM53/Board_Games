#include "XO4x4_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== XO4x4 Board ====================

XO4x4Board::XO4x4Board()
    : bgf::Board<char>(4, 4, BLANK) {
        board[0][0] = 'O'; board[0][1] = 'X'; board[0][2] = 'O'; board[0][3] = 'X';
        board[3][0] = 'X'; board[3][1] = 'O'; board[3][2] = 'X'; board[3][3] = 'O';
}

bool XO4x4Board::update_board(const bgf::Move<char>& move) {
    std::optional<int> oldX = move.get_from_x();
    std::optional<int> oldY = move.get_from_y();
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!oldX.has_value() || !oldY.has_value()) {
        return false;
    }

    if (!in_bounds(oldX.value(), oldY.value()) || !in_bounds(x, y)) {
        return false;
    }

    int dx = x - oldX.value();
    int dy = y - oldY.value();
    if (dx * dx + dy * dy != 1) {
        return false;
    }

    if (board[oldX.value()][oldY.value()] != sym || board[x][y] != BLANK) {
        return false;
    }

    board[oldX.value()][oldY.value()] = BLANK;
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool XO4x4Board::undo_move(const bgf::Move<char>& move) {
    std::optional<int> oldX = move.get_from_x();
    std::optional<int> oldY = move.get_from_y();
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!oldX.has_value() || !oldY.has_value()) {
        return false;
    }

    if (!in_bounds(oldX.value(), oldY.value()) || !in_bounds(x, y)) {
        return false;
    }

    if (board[x][y] != sym || board[oldX.value()][oldY.value()] != BLANK) {
        return false;
    }

    board[oldX.value()][oldY.value()] = sym;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool XO4x4Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 4; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[i][1] == s && board[i][2] == s && board[i][3] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s) ||
            (board[1][i] == s && board[2][i] == s && board[3][i] == s)) {
            return true;
        }
    }

    for (int row = 0; row <= 1; ++row) {
        for (int col = 0; col <= 1; ++col) {

            bool mainDiagonalWin = board[row][col] == s &&
                                   board[row + 1][col + 1] == s &&
                                   board[row + 2][col + 2] == s ;

            bool antiDiagonalWin = board[row][col + 2] == s &&
                                   board[row + 1][col + 1] == s &&
                                   board[row + 2][col] == s ;

            if (mainDiagonalWin || antiDiagonalWin) return true;
        }
    }

    return false;
}

bool XO4x4Board::is_draw(const bgf::Player<char>& player) const {
    
    char opponentSymbol = (player.get_symbol() == 'X') ? 'O' : 'X';
    return !is_win(player) && get_valid_moves(opponentSymbol).empty();
}

std::unique_ptr<bgf::Board<char>> XO4x4Board::clone() const {
    return std::make_unique<XO4x4Board>(*this);
}

std::vector<bgf::Move<char>> XO4x4Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(16);

    const int stepX[4] = { -1, 1, 0, 0 };
    const int stepY[4] = { 0, 0, -1, 1 };

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;

            for (int k = 0; k < 4; ++k) {
                int x = i + stepX[k];
                int y = j + stepY[k];

                if (in_bounds(x, y) && board[x][y] == BLANK) {
                    moves.emplace_back(x, y, symbol, i, j);
                }
            }
        }
    }
    return moves;
}

// ==================== XO4x4 Player ====================

XO4x4MinimaxPlayer::XO4x4MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char XO4x4MinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int XO4x4MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= 6) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}
 
std::optional<bgf::Move<char>> XO4x4MinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== XO4x4ConsoleUI ====================

XO4x4ConsoleUI::XO4x4ConsoleUI()
    : bgf::ConsoleUI<char>(4) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO4x4ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<XO4x4MinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> XO4x4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y, oldX, oldY;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter origin x and origin y (0 to 3): ";

    while (!(std::cin >> oldX >> oldY) || oldX < 0 || oldX > 3 || oldY < 0 || oldY > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 3: ";
    }

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter new x and new y (0 to 3): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 3 || y < 0 || y > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 3: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol(), oldX, oldY);
}