#include "Infinity_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <map>

//==================== Infinity_Game_Board ====================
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
