#include "WordXO_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>

// ==================== WordXOBoard ====================

WordXOBoard::WordXOBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary();
}

void WordXOBoard::load_dictionary() {
    const std::vector<std::string> paths = {
        "dict.txt",
        "src/dict.txt",
        "../src/dict.txt",
        "../../src/dict.txt"
    };

    std::ifstream file;
    for (const auto& path : paths) {
        file.open(path);
        if (file.is_open()) break;
        file.clear();
    }

    if (!file.is_open()) {
        std::cerr << "Warning: Could not open dict.txt!\n";
        return;
    }

    std::string word;
    while (file >> word) {
        if (word.size() == 3) {
            for (char& ch : word) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            dictionary.insert(word);
        }
    }
}

bool WordXOBoard::is_valid_word(char a, char b, char c) const {
    if (a == BLANK || b == BLANK || c == BLANK) return false;
    std::string w{a, b, c};
    return dictionary.find(w) != dictionary.end();
}

bool WordXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK || !std::isalpha(static_cast<unsigned char>(letter))) {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordXOBoard::is_win(const bgf::Player<char>& /*player*/) const {
    // Check rows and columns
    for (int i = 0; i < 3; ++i) {
        if (is_valid_word(board[i][0], board[i][1], board[i][2]) ||
            is_valid_word(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    // Check main and anti-diagonals
    return is_valid_word(board[0][0], board[1][1], board[2][2]) ||
           is_valid_word(board[0][2], board[1][1], board[2][0]);
}

bool WordXOBoard::is_lose(const bgf::Player<char>& /*player*/) const {
    return false;
}

bool WordXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordXOBoard::clone() const {
    return std::make_unique<WordXOBoard>(*this);
}

std::vector<bgf::Move<char>> WordXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    // For RandomPlayer ('1' or '2' passed as default symbol), generate random letters
    if (symbol == '1' || symbol == '2') {
        static std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int> dist(0, 25);

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) {
                    char rand_char = static_cast<char>('A' + dist(rng));
                    moves.emplace_back(i, j, rand_char);
                }
            }
        }
        return moves;
    }

    char upper_sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, upper_sym);
            }
        }
    }
    return moves;
}

// ==================== WordXOAIPlayer ====================

WordXOAIPlayer::WordXOAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> WordXOAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    auto sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<std::pair<int, int>> empty_cells;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (sim_board->get_cell(r, c) == ' ') {
                empty_cells.emplace_back(r, c);
            }
        }
    }
    if (empty_cells.empty()) return std::nullopt;

    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);

    // 1. Check if any (cell, letter) wins immediately
    for (const auto& [r, c] : empty_cells) {
        for (char ch = 'A'; ch <= 'Z'; ++ch) {
            bgf::Move<char> m(r, c, ch);
            sim_board->update_board(m);
            bool wins = sim_board->is_win(self_probe);
            sim_board->undo_move(m);
            if (wins) return m;
        }
    }

    // 2. Avoid giving the opponent an immediate winning move
    std::vector<bgf::Move<char>> safe_moves;
    for (const auto& [r, c] : empty_cells) {
        for (char ch : {'E', 'A', 'O', 'T', 'S', 'R', 'N', 'I', 'L', 'D', 'C', 'P', 'M', 'B', 'G', 'H', 'W', 'F', 'Y', 'U', 'K', 'V', 'J', 'X', 'Q', 'Z'}) {
            bgf::Move<char> m(r, c, ch);
            sim_board->update_board(m);

            bool opp_can_win = false;
            for (const auto& [r2, c2] : empty_cells) {
                if (r2 == r && c2 == c) continue;
                for (char ch2 = 'A'; ch2 <= 'Z'; ++ch2) {
                    bgf::Move<char> m2(r2, c2, ch2);
                    sim_board->update_board(m2);
                    if (sim_board->is_win(self_probe)) {
                        opp_can_win = true;
                    }
                    sim_board->undo_move(m2);
                    if (opp_can_win) break;
                }
                if (opp_can_win) break;
            }

            sim_board->undo_move(m);
            if (!opp_can_win) {
                safe_moves.push_back(m);
            }
        }
    }

    static std::mt19937 rng(std::random_device{}());
    if (!safe_moves.empty()) {
        std::uniform_int_distribution<size_t> dist(0, safe_moves.size() - 1);
        return safe_moves[dist(rng)];
    }

    // Fallback if every move allows opponent to win
    std::uniform_int_distribution<size_t> cell_dist(0, empty_cells.size() - 1);
    auto [r, c] = empty_cells[cell_dist(rng)];
    return bgf::Move<char>(r, c, 'E');
}

// ==================== WordXOConsoleUI ====================

WordXOConsoleUI::WordXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char id) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, id);
        case bgf::PlayerType::AI:
            return std::make_shared<WordXOAIPlayer>(name, id);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, id, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;

    std::cout << "\n" << player.get_name()
              << ", enter row (0-2), column (0-2), and a letter (A-Z): ";

    while (!(std::cin >> x >> y >> letter) ||
           x < 0 || x > 2 || y < 0 || y > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), col (0-2), and an English letter (A-Z): ";
    }

    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}