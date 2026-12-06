#include "Numerical_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol(); 
    if (!in_bounds(x, y) || board[x][y] != BLANK || num < 1 || num > 9 || used_numbers.count(num)) {
        return false;
    }

    bool is_odd_turn = (n_moves % 2 == 0);
    if (is_odd_turn && (num % 2 == 0)) return false;  
    if (!is_odd_turn && (num % 2 != 0)) return false;

    board[x][y] = num;
    used_numbers.insert(num);
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    int num = board[x][y];
    used_numbers.erase(num); 
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    auto check_line = [](int a, int b, int c) {
        return (a != BLANK && b != BLANK && c != BLANK) && (a + b + c == 15);
    };

    for (int i = 0; i < 3; ++i) {
        if (check_line(board[i][0], board[i][1], board[i][2]) || // Rows
            check_line(board[0][i], board[1][i], board[2][i])) { // Columns
            return true;
        }
    }

    return check_line(board[0][0], board[1][1], board[2][2]) || //  Main Diagonal
           check_line(board[0][2], board[1][1], board[2][0]);   
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int player_id) const {
    std::vector<bgf::Move<int>> moves;
    bool is_odd_player = (player_id % 2 != 0);

    std::vector<int> available_nums;
    for (int num = (is_odd_player ? 1 : 2); num <= 9; num += 2) {
        if (!used_numbers.count(num)) {
            available_nums.push_back(num);
        }
    }

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == BLANK) {
                for (int num : available_nums) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }
    return moves;
}