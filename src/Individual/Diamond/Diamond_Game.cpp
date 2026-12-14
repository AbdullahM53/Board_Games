#include "Diamond_Game.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, BLOCKED_CELL) {
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            if (is_diamond_cell(r, c)) {
                board[r][c] = EMPTY_CELL;
            }
        }
    }
}

bool DiamondBoard::is_diamond_cell(int r, int c) {
    return r >= 0 && r < 7 && c >= 0 && c < 7 && (std::abs(r - 3) + std::abs(c - 3) <= 3);
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_diamond_cell(x, y) || board[x][y] != EMPTY_CELL) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_diamond_cell(x, y) || board[x][y] == EMPTY_CELL) {
        return false;
    }

    board[x][y] = EMPTY_CELL;
    --n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Directions: (dr, dc) -> 0: horizontal, 1: vertical, 2: diag \, 3: diag /
    constexpr int dr[4] = {0, 1, 1, 1};
    constexpr int dc[4] = {1, 0, 1, -1};

    std::vector<LineSegment> lines_of_3;
    std::vector<LineSegment> lines_of_4;

    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            if (board[r][c] != s) continue;

            for (int d = 0; d < 4; ++d) {
                // Collect segment of length 3 starting at (r, c)
                bool ok3 = true;
                std::vector<std::pair<int, int>> seg3;
                for (int k = 0; k < 3; ++k) {
                    int nr = r + k * dr[d];
                    int nc = c + k * dc[d];
                    if (!is_diamond_cell(nr, nc) || board[nr][nc] != s) {
                        ok3 = false;
                        break;
                    }
                    seg3.emplace_back(nr, nc);
                }
                if (ok3) {
                    lines_of_3.push_back({d, seg3});

                    // Extend to length 4 if possible
                    int r4 = r + 3 * dr[d];
                    int c4 = c + 3 * dc[d];
                    if (is_diamond_cell(r4, c4) && board[r4][c4] == s) {
                        seg3.emplace_back(r4, c4);
                        lines_of_4.push_back({d, std::move(seg3)});
                    }
                }
            }
        }
    }

    if (lines_of_3.empty() || lines_of_4.empty()) {
        return false;
    }

    // Must simultaneously have a line of 3 and a line of 4 in DIFFERENT directions,
    // sharing at most 1 common mark.
    for (const auto& l3 : lines_of_3) {
        for (const auto& l4 : lines_of_4) {
            if (l3.dir == l4.dir) continue;

            int shared = 0;
            for (const auto& cell3 : l3.cells) {
                for (const auto& cell4 : l4.cells) {
                    if (cell3 == cell4) {
                        ++shared;
                    }
                }
            }

            if (shared <= 1) {
                return true;
            }
        }
    }

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    // Order moves from center outward so Alpha-Beta pruning cuts branches faster
    static const std::vector<std::pair<int, int>> ordered_cells = {
        {3, 3},
        {2, 3}, {4, 3}, {3, 2}, {3, 4},
        {2, 2}, {2, 4}, {4, 2}, {4, 4},
        {1, 3}, {5, 3}, {3, 1}, {3, 5},
        {1, 2}, {1, 4}, {5, 2}, {5, 4},
        {2, 1}, {4, 1}, {2, 5}, {4, 5},
        {0, 3}, {6, 3}, {3, 0}, {3, 6}
    };

    for (const auto& [r, c] : ordered_cells) {
        if (board[r][c] == EMPTY_CELL) {
            moves.emplace_back(r, c, symbol);
        }
    }
    return moves;
}

// ==================== DiamondAIPlayer ====================

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondAIPlayer::evaluate_board(const bgf::Board<char>& sim_board) const {
    char me = this->symbol;
    char opp = opponent_symbol();

    constexpr int dr[4] = {0, 1, 1, 1};
    constexpr int dc[4] = {1, 0, 1, -1};

    int score = 0;

    // Center control bonus
    if (sim_board.get_cell(3, 3) == me) score += 15;
    else if (sim_board.get_cell(3, 3) == opp) score -= 15;

    // Heuristic: reward 2-in-a-row and 3-in-a-row potential across directions
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            if (!DiamondBoard::is_diamond_cell(r, c)) continue;

            for (int d = 0; d < 4; ++d) {
                int me_cnt = 0, opp_cnt = 0, empty_cnt = 0;
                bool valid_window = true;

                for (int k = 0; k < 4; ++k) {
                    int nr = r + k * dr[d];
                    int nc = c + k * dc[d];
                    if (!DiamondBoard::is_diamond_cell(nr, nc)) {
                        valid_window = false;
                        break;
                    }
                    char cell = sim_board.get_cell(nr, nc);
                    if (cell == me) ++me_cnt;
                    else if (cell == opp) ++opp_cnt;
                    else ++empty_cnt;
                }

                if (!valid_window) continue;

                if (opp_cnt == 0 && me_cnt > 0) {
                    if (me_cnt == 3) score += 40;
                    else if (me_cnt == 2) score += 10;
                } else if (me_cnt == 0 && opp_cnt > 0) {
                    if (opp_cnt == 3) score -= 45;
                    else if (opp_cnt == 2) score -= 12;
                }
            }
        }
    }

    return score;
}

int DiamondAIPlayer::alphabeta(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10000 - depth * 100;
    if (sim_board.is_win(opp_probe)) return depth * 100 - 10000;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= 3) return evaluate_board(sim_board);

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

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    auto sim_board = board->clone();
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

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() < 7 || matrix[0].size() < 7) return;

    std::cout << "\n       0   1   2   3   4   5   6\n";
    for (int r = 0; r < 7; ++r) {
        std::cout << "  " << r << "  ";
        for (int c = 0; c < 7; ++c) {
            if (DiamondBoard::is_diamond_cell(r, c)) {
                std::cout << "[" << matrix[r][c] << "] ";
            } else {
                std::cout << "    ";
            }
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondAIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col inside the diamond (0-6, |r-3|+|c-3|<=3): ";

    while (!(std::cin >> x >> y) || !DiamondBoard::is_diamond_cell(x, y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid cell! Enter valid diamond coordinates (row 0-6, col 0-6): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}