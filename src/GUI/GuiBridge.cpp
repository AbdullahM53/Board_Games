#include "GuiBridge.h"
#include "WordXO_Game.h"
#include "Diamond_Game.h"
#include "XO5x5_Game.h"
#include "Individual/Misere/Misere_Game.h"
#include "XO4x4_Game.h"
#include "Pyramid_Game.h"
#include "Memory_Game.h"
#include "Infinity_Game.h"
#include "Numerical_Game.h"
#include "FourInARow_Game.h"
#include "SUS_Game.h"
#include <algorithm>
#include <cmath>

using json = nlohmann::json;

// ==================== Adapter for int-based Numerical Game ====================
class NumericalCharAdapterBoard : public bgf::Board<char> {
private:
    NumericalBoard inner;
    static int char_to_num(char c) { return (c >= '1' && c <= '9') ? (c - '0') : 0; }
    static char num_to_char(int n) { return (n >= 1 && n <= 9) ? static_cast<char>('0' + n) : ' '; }

    void sync_display() {
        const auto& mat = inner.get_board_matrix();
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                board[r][c] = num_to_char(mat[r][c]);
    }

public:
    NumericalCharAdapterBoard() : bgf::Board<char>(3, 3, ' ') {}

    std::vector<std::vector<char>> get_display_matrix() const override {
        return board;
    }

    bool update_board(const bgf::Move<char>& move) override {
        bgf::Move<int> imv(move.get_x(), move.get_y(), char_to_num(move.get_symbol()));
        if (inner.update_board(imv)) {
            ++n_moves;
            sync_display();
            return true;
        }
        return false;
    }

    bool undo_move(const bgf::Move<char>& move) override {
        bgf::Move<int> imv(move.get_x(), move.get_y(), char_to_num(move.get_symbol()));
        if (inner.undo_move(imv)) {
            --n_moves;
            sync_display();
            return true;
        }
        return false;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        bgf::Player<int> ip(player.get_name(), (player.get_symbol() == 'X') ? 1 : 2, player.get_type());
        return inner.is_win(ip);
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        bgf::Player<int> ip(player.get_name(), (player.get_symbol() == 'X') ? 1 : 2, player.get_type());
        return inner.is_draw(ip);
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<NumericalCharAdapterBoard>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char sym) const override {
        int pid = (sym == 'X') ? 1 : 2;
        std::vector<bgf::Move<char>> out;
        for (const auto& m : inner.get_valid_moves(pid)) {
            out.emplace_back(m.get_x(), m.get_y(), num_to_char(m.get_symbol()));
        }
        return out;
    }
};

class NumericalCharAIPlayer : public bgf::Player<char> {
public:
    NumericalCharAIPlayer(std::string name, char sym)
        : bgf::Player<char>(std::move(name), sym, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* b = get_board_ptr();
        if (!b) return std::nullopt;

        NumericalBoard sim;
        const auto& mat = b->get_board_matrix();
        std::vector<bgf::Move<int>> odds, evens;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                char ch = mat[r][c];
                if (ch >= '1' && ch <= '9') {
                    int val = ch - '0';
                    if (val % 2 != 0) odds.emplace_back(r, c, val);
                    else evens.emplace_back(r, c, val);
                }
            }
        }
        size_t max_len = std::max(odds.size(), evens.size());
        for (size_t i = 0; i < max_len; ++i) {
            if (i < odds.size()) sim.update_board(odds[i]);
            if (i < evens.size()) sim.update_board(evens[i]);
        }

        int pid = (symbol == 'X') ? 1 : 2;
        NumericalMinimaxPlayer ai(name, pid);
        ai.set_board_ptr(&sim);
        auto best = ai.choose_move();
        if (!best) return std::nullopt;
        return bgf::Move<char>(best->get_x(), best->get_y(), static_cast<char>('0' + best->get_symbol()));
    }
};

// ==================== GuiBridge Implementation ====================

std::shared_ptr<bgf::Board<char>> GuiBridge::create_board_by_id(const std::string& game_id, int& out_r, int& out_c) {
    if (game_id == "sus") {
        out_r = 3; out_c = 3;
        return std::make_shared<SUSBoard>();
    }
    if (game_id == "fourinarow") {
        out_r = 6; out_c = 7;
        return std::make_shared<FourInARowBoard>();
    }
    if (game_id == "numerical") {
        out_r = 3; out_c = 3;
        return std::make_shared<NumericalCharAdapterBoard>();
    }
    if (game_id == "word") {
        out_r = 3; out_c = 3;
        return std::make_shared<WordXOBoard>();
    }
    if (game_id == "diamond") {
        out_r = 7; out_c = 7;
        return std::make_shared<DiamondBoard>();
    }
    if (game_id == "xo5x5") {
        out_r = 5; out_c = 5;
        return std::make_shared<XO5x5Board>();
    }
    if (game_id == "memory") {
        out_r = 3; out_c = 3;
        return std::make_shared<MemoryBoard>();
    }
    if (game_id == "misere") {
        out_r = 3; out_c = 3;
        return std::make_shared<MisereBoard>();
    }
    if (game_id == "infinity") {
        out_r = 3; out_c = 3;
        return std::make_shared<Infinity_Game>();
    }
    if (game_id == "pyramid") {
        out_r = 3; out_c = 5;
        return std::make_shared<PyramidBoard>();
    }
    if (game_id == "xo4x4") {
        out_r = 4; out_c = 4;
        return std::make_shared<XO4x4Board>();
    }

    out_r = 3; out_c = 3;
    return std::make_shared<NumericalCharAdapterBoard>();
}

std::shared_ptr<bgf::Player<char>> GuiBridge::create_ai_player(const std::string& game_id, const std::string& name, char sym) {
    if (game_id == "sus")        return std::make_shared<SUSMinimaxPlayer>(name, sym);
    if (game_id == "fourinarow") return std::make_shared<FourInARowAI>(name, sym);
    if (game_id == "numerical") return std::make_shared<NumericalCharAIPlayer>(name, sym);
    if (game_id == "word")      return std::make_shared<WordXOAIPlayer>(name, sym);
    if (game_id == "diamond")   return std::make_shared<DiamondAIPlayer>(name, sym);
    if (game_id == "xo5x5")     return std::make_shared<XO5x5AIPlayer>(name, sym);
    if (game_id == "memory")    return std::make_shared<MemoryMinimaxPlayer>(name, sym);
    if (game_id == "pyramid")   return std::make_shared<PyramidMinimaxPlayer>(name, sym);
    if (game_id == "infinity")  return std::make_shared<InfinityMinimaxPlayer>(name, sym);
    if (game_id == "misere")    return std::make_shared<MisereMinimaxPlayer>(name, sym);
    if (game_id == "xo4x4")     return std::make_shared<XO4x4MinimaxPlayer>(name, sym);
    return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
}

int GuiBridge::estimate_win_probability(const BoardSlot& slot) const {
    if (!slot.engine || !slot.board) return 50;

    auto status = slot.engine->get_status();
    if (status == bgf::GameStatus::WIN) {
        return (slot.engine->get_current_player().get_symbol() == 'X') ? 100 : 0;
    }
    if (status == bgf::GameStatus::LOSE) {
        return (slot.engine->get_current_player().get_symbol() == 'X') ? 0 : 100;
    }
    if (status == bgf::GameStatus::DRAW) return 50;

    if (slot.game_id == "sus") {
        if (auto* bs = dynamic_cast<const SUSBoard*>(slot.board.get())) {
            int ss = bs->get_S_score();
            int su = bs->get_U_score();
            return 50 + std::clamp((ss - su) * 15, -45, 45);
        }
    }
    if (slot.game_id == "xo5x5") {
        if (auto* b5 = dynamic_cast<const XO5x5Board*>(slot.board.get())) {
            int sx = b5->count_three_in_a_row('X');
            int so = b5->count_three_in_a_row('O');
            return 50 + std::clamp((sx - so) * 15, -45, 45);
        }
    }

    int x_score = 0, o_score = 0;
    const auto& mat = slot.board->get_board_matrix();
    int r_cnt = static_cast<int>(mat.size());
    int c_cnt = r_cnt > 0 ? static_cast<int>(mat[0].size()) : 0;

    for (int r = 0; r < r_cnt; ++r) {
        for (int c = 0; c < c_cnt; ++c) {
            int center_bonus = (r == r_cnt / 2 && c == c_cnt / 2) ? 4 : 1;
            if (mat[r][c] == 'X') x_score += center_bonus;
            else if (mat[r][c] == 'O') o_score += center_bonus;
        }
    }

    int diff = std::clamp((x_score - o_score) * 5, -42, 42);
    return 50 + diff;
}

nlohmann::json GuiBridge::serialize_state() const {
    json res;
    res["dual_mode"] = dual_mode;
    res["online_mode"] = online_mode;
    res["local_symbol"] = std::string(1, local_symbol);
    res["active_slot"] = active_slot;
    res["boards"] = json::array();

    for (size_t i = 0; i < slots.size(); ++i) {
        const auto& s = slots[i];
        json b_json;
        b_json["index"] = i;
        b_json["game_id"] = s.game_id;
        b_json["rows"] = s.rows;
        b_json["cols"] = s.cols;
        b_json["win_prob_x"] = estimate_win_probability(s);
        b_json["history_count"] = s.history.size();

        if (s.engine && s.board) {
            auto st = s.engine->get_status();
            b_json["status"] = (st == bgf::GameStatus::IN_PROGRESS) ? "IN_PROGRESS" :
                               (st == bgf::GameStatus::WIN) ? "WIN" :
                               (st == bgf::GameStatus::LOSE) ? "LOSE" : "DRAW";
            b_json["status_message"] = s.engine->get_status_message();
            b_json["turn_name"] = s.engine->get_current_player().get_name();
            b_json["turn_symbol"] = std::string(1, s.engine->get_current_player().get_symbol());

            if (s.game_id == "sus") {
                if (auto* bs = dynamic_cast<const SUSBoard*>(s.board.get())) {
                    b_json["extra_info"] = "SUS Score -> S: " + std::to_string(bs->get_S_score()) +
                                           " | U: " + std::to_string(bs->get_U_score()) +
                                           " (" + std::to_string(bs->get_n_moves()) + "/9)";
                }
            }
            if (s.game_id == "xo5x5") {
                if (auto* b5 = dynamic_cast<const XO5x5Board*>(s.board.get())) {
                    b_json["extra_info"] = "3-in-a-row -> X: " + std::to_string(b5->count_three_in_a_row('X')) +
                                           " | O: " + std::to_string(b5->count_three_in_a_row('O')) +
                                           " (" + std::to_string(b5->get_n_moves()) + "/24)";
                }
            }

            const auto disp = s.board->get_display_matrix();
            json grid = json::array();
            for (int r = 0; r < s.rows; ++r) {
                json row_arr = json::array();
                for (int c = 0; c < s.cols; ++c) {
                    bool valid_cell = true;
                    char cell_val = disp[r][c];
                    if (s.game_id == "diamond") {
                        valid_cell = DiamondBoard::is_diamond_cell(r, c);
                        if (cell_val == '.') cell_val = ' ';
                    } else if (s.game_id == "pyramid") {
                        valid_cell = (std::abs(c - 2) <= r);
                        if (cell_val == '#') cell_val = ' ';
                    }
                    row_arr.push_back({
                        {"val", std::string(1, cell_val)},
                        {"valid", valid_cell}
                    });
                }
                grid.push_back(row_arr);
            }
            b_json["grid"] = grid;
        }
        res["boards"].push_back(b_json);
    }

    return res;
}

std::string GuiBridge::start_session(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    if (args.is_discarded()) return serialize_state().dump();

    std::string g1 = args.value("game1", "numerical");
    std::string g2 = args.value("game2", "word");
    std::string mode = args.value("mode", "ai");
    dual_mode = args.value("dual", false);
    online_mode = false;
    local_symbol = args.value("local_symbol", "X")[0];
    std::string p1_name = args.value("p1_name", "Player X");
    std::string p2_name = args.value("p2_name", (mode == "ai") ? "Smart AI" : "Player O");

    slots.clear();
    active_slot = 0;

    auto init_slot = [&](const std::string& gid) {
        BoardSlot slot;
        slot.game_id = gid;
        slot.board = create_board_by_id(gid, slot.rows, slot.cols);

        char sym1 = (gid == "sus") ? 'S' : 'X';
        char sym2 = (gid == "sus") ? 'U' : 'O';
        auto p1 = std::make_shared<bgf::Player<char>>(p1_name, sym1, bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2;
        if (mode == "ai") {
            p2 = create_ai_player(gid, p2_name, sym2);
        } else {
            p2 = std::make_shared<bgf::Player<char>>(p2_name, sym2, bgf::PlayerType::HUMAN);
        }

        slot.engine = std::make_unique<bgf::GameEngine<char>>(slot.board, std::array{p1, p2}, nullptr);
        slots.push_back(std::move(slot));
    };

    init_slot(g1);
    if (dual_mode) {
        init_slot(g2);
    }

    return serialize_state().dump();
}

std::string GuiBridge::submit_move(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    if (args.is_discarded()) return serialize_state().dump();

    int slot_idx = args.value("slot", 0);
    int x = args.value("x", -1);
    int y = args.value("y", -1);
    int from_x = args.value("from_x", -1);
    int from_y = args.value("from_y", -1);
    std::string custom_sym = args.value("symbol", "");

    if (slot_idx < 0 || slot_idx >= static_cast<int>(slots.size())) {
        return serialize_state().dump();
    }

    auto& slot = slots[slot_idx];
    if (slot.engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        return serialize_state().dump();
    }

    char sym = custom_sym.empty()
        ? slot.engine->get_current_player().get_symbol()
        : custom_sym[0];

    bgf::Move<char> mv = (from_x >= 0 && from_y >= 0)
        ? bgf::Move<char>(x, y, sym, from_x, from_y)
        : bgf::Move<char>(x, y, sym);

    if (slot.engine->submit_move(mv)) {
        slot.history.push_back(mv);
        active_slot = slot_idx;

        if (slot.engine->get_status() == bgf::GameStatus::IN_PROGRESS &&
            slot.engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            if (slot.engine->step_ai()) {
                slot.history.emplace_back(-1, -1, 'O');
            }
        }
    }

    return serialize_state().dump();
}

std::string GuiBridge::apply_remote_move(const std::string& json_args) {
    return serialize_state().dump();
}

std::string GuiBridge::use_ai_lifeline(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    int slot_idx = args.is_discarded() ? 0 : args.value("slot", 0);

    if (slot_idx >= 0 && slot_idx < static_cast<int>(slots.size())) {
        auto& slot = slots[slot_idx];
        if (slot.engine->get_status() == bgf::GameStatus::IN_PROGRESS) {
            char cur_sym = slot.engine->get_current_player().get_symbol();
            auto temp_ai = create_ai_player(slot.game_id, "LifelineAI", cur_sym);
            temp_ai->set_board_ptr(slot.board.get());
            auto best = temp_ai->choose_move();
            if (best && slot.engine->submit_move(*best)) {
                slot.history.push_back(*best);
                if (slot.engine->get_status() == bgf::GameStatus::IN_PROGRESS &&
                    slot.engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                    if (slot.engine->step_ai()) {
                        slot.history.emplace_back(-1, -1, 'O');
                    }
                }
            }
        }
    }
    return serialize_state().dump();
}

std::string GuiBridge::jump_to_history(const std::string& json_args) {
    auto args = json::parse(json_args, nullptr, false);
    if (args.is_discarded()) return serialize_state().dump();

    int slot_idx = args.value("slot", 0);
    int target_step = args.value("step", 0);

    if (slot_idx < 0 || slot_idx >= static_cast<int>(slots.size())) {
        return serialize_state().dump();
    }

    auto& slot = slots[slot_idx];
    target_step = std::clamp(target_step, 0, static_cast<int>(slot.history.size()));

    std::vector<bgf::Move<char>> saved_moves(slot.history.begin(), slot.history.begin() + target_step);
    slot.board = create_board_by_id(slot.game_id, slot.rows, slot.cols);
    char sym1 = (slot.game_id == "sus") ? 'S' : 'X';
    char sym2 = (slot.game_id == "sus") ? 'U' : 'O';
    auto p1 = std::make_shared<bgf::Player<char>>(slot.game_id == "sus" ? "Player S" : "Player X", sym1, bgf::PlayerType::HUMAN);
    auto p2 = std::make_shared<bgf::Player<char>>(slot.game_id == "sus" ? "Player U" : "Player O", sym2, bgf::PlayerType::HUMAN);
    slot.engine = std::make_unique<bgf::GameEngine<char>>(slot.board, std::array{p1, p2}, nullptr);
    slot.history.clear();

    for (const auto& mv : saved_moves) {
        if (mv.get_x() >= 0 && slot.engine->submit_move(mv)) {
            slot.history.push_back(mv);
        }
    }

    return serialize_state().dump();
}

std::string GuiBridge::get_state() {
    return serialize_state().dump();
}




