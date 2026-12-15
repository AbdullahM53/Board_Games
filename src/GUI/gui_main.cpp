#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <memory>
#include <string>
#include "webview/webview.h"
#include "GuiBridge.h"

namespace fs = std::filesystem;

static std::string get_web_entry_url() {
    wchar_t exe_path[MAX_PATH];
    GetModuleFileNameW(nullptr, exe_path, MAX_PATH);
    fs::path dir = fs::path(exe_path).parent_path();
    fs::path html_file = dir / "web" / "index.html";

    // Fallback during development if running from a nested build folder
    if (!fs::exists(html_file)) {
        fs::path dev_path = fs::current_path() / "src" / "GUI" / "web" / "index.html";
        if (fs::exists(dev_path)) html_file = dev_path;
    }

    std::string uri = "file:///" + html_file.generic_string();
    return uri;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    try {
        webview::webview w(true, nullptr);
        w.set_title("FCAI BoardGame Suite — Arena & Voice Workstation");
        w.set_size(1360, 820, WEBVIEW_HINT_NONE);

        auto bridge = std::make_shared<GuiBridge>();

        w.bind("cpp_start_session", [bridge](const std::string& req) -> std::string {
            auto arr = nlohmann::json::parse(req);
            std::string arg = arr.empty() ? "{}" : arr[0].get<std::string>();
            return bridge->start_session(arg);
        });

        w.bind("cpp_submit_move", [bridge](const std::string& req) -> std::string {
            auto arr = nlohmann::json::parse(req);
            std::string arg = arr.empty() ? "{}" : arr[0].get<std::string>();
            return bridge->submit_move(arg);
        });

        w.bind("cpp_remote_move", [bridge](const std::string& req) -> std::string {
            auto arr = nlohmann::json::parse(req);
            std::string arg = arr.empty() ? "{}" : arr[0].get<std::string>();
            return bridge->apply_remote_move(arg);
        });

        w.bind("cpp_ai_lifeline", [bridge](const std::string& req) -> std::string {
            auto arr = nlohmann::json::parse(req);
            std::string arg = arr.empty() ? "{}" : arr[0].get<std::string>();
            return bridge->use_ai_lifeline(arg);
        });

        w.bind("cpp_jump_history", [bridge](const std::string& req) -> std::string {
            auto arr = nlohmann::json::parse(req);
            std::string arg = arr.empty() ? "{}" : arr[0].get<std::string>();
            return bridge->jump_to_history(arg);
        });

        w.bind("cpp_get_state", [bridge](const std::string&) -> std::string {
            return bridge->get_state();
        });

        w.navigate(get_web_entry_url());
        w.run();
    }
    catch (const std::exception& e) {
        MessageBoxA(nullptr, e.what(), "BoardGameSuite Error", MB_ICONERROR | MB_OK);
        return 1;
    }
    return 0;
}