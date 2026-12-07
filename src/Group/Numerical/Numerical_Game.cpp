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

// ==================== NumericalMinimaxPlayer ====================

NumericalMinimaxPlayer::NumericalMinimaxPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI),
      opponent_symbol(symbol % 2 == 0 ? 1 : 2) {
}

int NumericalMinimaxPlayer::minimax(bgf::Board<int>& sim_board, int depth, bool is_my_turn, int alpha, int beta) const {
    if (sim_board.is_win(*this)) {
        return is_my_turn ? depth - 10 : 10 - depth;
    }
    if (sim_board.is_draw(*this)) return 0;

    int current_symbol = is_my_turn ? symbol : opponent_symbol;
    std::vector<bgf::Move<int>> possible_moves = sim_board.get_valid_moves(current_symbol);

    if (is_my_turn) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : possible_moves) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false, alpha, beta));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : possible_moves) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true, alpha, beta));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<int>> NumericalMinimaxPlayer::choose_move() {
    const bgf::Board<int>* real_board = this->get_board_ptr();
    if (!real_board) return std::nullopt;

    std::unique_ptr<bgf::Board<int>> sim_board = real_board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<int>> candidate_moves = sim_board->get_valid_moves(this->symbol);
    if (candidate_moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<int>> best_move = std::nullopt;

    for (const auto& move : candidate_moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false,
                            std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int number) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, number);
        case bgf::PlayerType::AI:
            return std::make_shared<NumericalMinimaxPlayer>(name, number);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, number, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player odd", 1),
        create_player("Player even", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    bool is_odd = (player.get_symbol() == 1);

    std::cout << "\n" << player.get_name() << " (" << (is_odd ? "Odd" : "Even")
              << "), enter x and y (0 to 2): ";

    int x, y;
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    // الأرقام المستخدمة بنجيبها من البورد نفسه
    std::set<int> used;
    if (const bgf::Board<int>* b = player.get_board_ptr()) {
        for (const auto& row : b->get_board_matrix())
            for (int v : row)
                if (v != 0) used.insert(v);
    }

    std::cout << "Choose " << (is_odd ? "an odd" : "an even")
              << " number from the available numbers: [";
    bool first = true;
    for (int i = (is_odd ? 1 : 2); i <= 9; i += 2) {
        if (!used.count(i)) {
            if (!first) std::cout << ", ";
            std::cout << i;
            first = false;
        }
    }
    std::cout << "]\n";

    int number;
    while (!(std::cin >> number)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid number, try again: ";
    }

    return bgf::Move<int>(x, y, number);
}