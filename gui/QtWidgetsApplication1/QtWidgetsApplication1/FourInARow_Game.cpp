#include "FourInARow_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== FourInARowBoard ====================
FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int y = move.get_y();
    char sym = move.get_symbol();

	if (y < 0 || y >= 7) {
		return false;
	}
	
	for (int x = 5; x >= 0; --x) {
		if (board[x][y] == BLANK) {
			board[x][y] = sym;
			++n_moves;
			return true;
		}
	}
	return false;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
	int x = move.get_x();
	int y = move.get_y();

	if (!in_bounds(x, y) || board[x][y] == BLANK) {
		return false;
	}

	board[x][y] = BLANK;
	--n_moves;
	return true;
}


bool FourInARowBoard::checkDirection(int r, int c, int dr, int dc , char s) const {
    for (int step = 0; step < 4; ++step) {
        int nr = r + step * dr;
        int nc = c + step * dc;
        if (nr < 0 || nr >= rows || nc < 0 || nc >= columns || board[nr][nc] != s) {
            return false;
        }
    }
    return true;
}

bool FourInARowBoard::checkWin(char s) const {
    const int dirs[4][2] = { { 0, 1 },{ 1, 0 },{ 1, 1 },{ -1, 1 } };
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != s) continue;
            for (auto& d : dirs) {
                if (checkDirection(r, c, d[0], d[1], s)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    return checkWin(s);
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
	return n_moves == 42 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(columns);

    for (int j = 0; j < columns; ++j) {
        
        for (int i = rows - 1; i >= 0; --i) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
                break; 
            }
        }
    }
    return moves;
}

// ==================== FourInARowAI ====================


FourInARowAI::FourInARowAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourInARowAI::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}


int FourInARowAI::score_window(const std::array<char, 4>& window, char ai_sym, char opp_sym) const {
    int ai_count = 0;
    int opp_count = 0;
    int empty_count = 0;

    for (char cell : window) {
        if (cell == ai_sym) ++ai_count;
        else if (cell == opp_sym) ++opp_count;
        else ++empty_count;
    }

    if (ai_count == 4) return 1000;
    if (ai_count == 3 && empty_count == 1) return 10;
    if (ai_count == 2 && empty_count == 2) return 3;

   
    if (opp_count == 3 && empty_count == 1) return -80;

    return 0;
}


int FourInARowAI::evaluate_board(const bgf::Board<char>& sim_board) const {
    const int rows = sim_board.get_rows();       
    const int cols = sim_board.get_columns();    
    const char ai_sym = this->symbol;
    const char opp_sym = opponent_symbol();
    int score = 0;

   
    int center_col = cols / 2;
    int center_count = 0;
    for (int r = 0; r < rows; ++r) {
        if (sim_board.get_cell(r, center_col) == ai_sym) {
            ++center_count;
        }
    }
    score += center_count * 4;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char, 4> window = {
                sim_board.get_cell(r, c),
                sim_board.get_cell(r, c + 1),
                sim_board.get_cell(r, c + 2),
                sim_board.get_cell(r, c + 3)
            };
            score += score_window(window, ai_sym, opp_sym);
        }
    }

    for (int c = 0; c < cols; ++c) {
        for (int r = 0; r <= rows - 4; ++r) {
            std::array<char, 4> window = {
                sim_board.get_cell(r, c),
                sim_board.get_cell(r + 1, c),
                sim_board.get_cell(r + 2, c),
                sim_board.get_cell(r + 3, c)
            };
            score += score_window(window, ai_sym, opp_sym);
        }
    }

    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char, 4> window = {
                sim_board.get_cell(r, c),
                sim_board.get_cell(r + 1, c + 1),
                sim_board.get_cell(r + 2, c + 2),
                sim_board.get_cell(r + 3, c + 3)
            };
            score += score_window(window, ai_sym, opp_sym);
        }
    }

    for (int r = 3; r < rows; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char, 4> window = {
                sim_board.get_cell(r, c),
                sim_board.get_cell(r - 1, c + 1),
                sim_board.get_cell(r - 2, c + 2),
                sim_board.get_cell(r - 3, c + 3)
            };
            score += score_window(window, ai_sym, opp_sym);
        }
    }

    return score;
}

int FourInARowAI::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return WIN_SCORE - depth;
    if (sim_board.is_win(opp_probe)) return depth - WIN_SCORE;
    if (sim_board.is_draw(self_probe)) return 0;

    if (depth >= MAX_DEPTH) {
        return evaluate_board(sim_board);
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break; 
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (beta <= alpha) break; 
        }
        return best_score;
    }
}


std::optional<bgf::Move<char>> FourInARowAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    
    const int center_col = sim_board->get_columns() / 2;
    std::sort(candidates.begin(), candidates.end(), [center_col](const auto& a, const auto& b) {
        return std::abs(a.get_y() - center_col) < std::abs(b.get_y() - center_col);
        });

    int best_score = std::numeric_limits<int>::min();
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== FourInARowAI ====================

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowAI>(name, symbol);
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

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), Enter number of column[0-6]:  ";

    while (!(std::cin >> y) || y < 0 || y >= 7) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a number between 0 and 6: ";
    }

    return bgf::Move<char>(0, y, player.get_symbol());
}