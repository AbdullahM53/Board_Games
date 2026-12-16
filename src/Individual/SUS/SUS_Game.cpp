#include "SUS_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== SUSBoard ====================
SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
	check_for_SUS(move);
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }
    if (!point_history.empty()) {
        auto last_point = point_history.top();
        point_history.pop();
        if (last_point.first == 'S') {
            playerS_score -= last_point.second;
        } else if (last_point.first == 'U') {
            playerU_score -= last_point.second;
        }   
    }
    board[x][y] = BLANK;
    --n_moves;
    return true;
}


bool SUSBoard::check_for_SUS(const bgf::Move<char>& move) {
    char s = move.get_symbol();
    int x = move.get_x();
    int y = move.get_y();

    if (x < 0 || x >= 3 || y < 0 || y >= 3)
        return false;

    int dx[] = { 0, 1, 1, 1 };
    int dy[] = { 1, 0, 1, -1 };

    int points = 0;

    for (int d = 0; d < 4; d++) {

        for (int pos = 0; pos < 3; pos++) {

            int start_x = x - pos * dx[d];
            int start_y = y - pos * dy[d];

            int mid_x = start_x + dx[d];
            int mid_y = start_y + dy[d];

            int end_x = start_x + 2 * dx[d];
            int end_y = start_y + 2 * dy[d];

            if (start_x < 0 || start_x >= 3 ||
                start_y < 0 || start_y >= 3 ||
                end_x < 0 || end_x >= 3 ||
                end_y < 0 || end_y >= 3)
                continue;

            if (board[start_x][start_y] == 'S' &&
                board[mid_x][mid_y] == 'U' &&
                board[end_x][end_y] == 'S') {

                points++;
            }
        }
    }
	point_history.push({s, points});
    if (s == 'S')
        playerS_score += points;
    else if (s == 'U')
        playerU_score += points;

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
	char s = player.get_symbol();
    if (n_moves == 9) {
        if (s == 'S') {
            return playerS_score > playerU_score;
        }
        else if (s == 'U') {
            return playerU_score > playerS_score;
        }
    }
	return false;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
	return n_moves == 9 && playerS_score == playerU_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== SUSAI ====================


SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    auto* sus = dynamic_cast<SUSBoard*>(&sim_board);
    if (!sus) return 0;

    if (sus->get_n_moves() == 9) {
        int diff = (this->symbol == 'S')
            ? sus->get_S_score() - sus->get_U_score()
            : sus->get_U_score() - sus->get_S_score();

        if (diff > 0) return 100 + diff * 10 - depth;
        if (diff < 0) return -100 + diff * 10 + depth;
        return 0;
    }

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

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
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
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================  

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2) [try to create a SUS move] : ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
