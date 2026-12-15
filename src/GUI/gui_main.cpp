#include "webview/webview.h"
#include "GuiBridge.h"
#include <filesystem>
#include <string>

#ifdef _WIN32
#include <windows.h>
#elif __APPLE__
#include <mach-o/dyld.h>
#include <climits>
#endif

namespace fs = std::filesystem;

static fs::path get_exe_dir() {
#ifdef _WIN32
    char buf[MAX_PATH];
    GetModuleFileNameA(nullptr, buf, MAX_PATH);
    return fs::path(buf).parent_path();
#elif __APPLE__
    char buf[PATH_MAX];
    uint32_t size = sizeof(buf);
    if (_NSGetExecutablePath(buf, &size) == 0) {
        return fs::weakly_canonical(fs::path(buf)).parent_path();
    }
    return fs::current_path();
#else
    return fs::current_path();
#endif
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
#else
int main() {
#endif
    fs::path exeDir = get_exe_dir();
    fs::current_path(exeDir);

    GuiBridge bridge;
    webview::webview w(false, nullptr);
    w.set_title("FCAI BoardGame Suite — Arena Workstation");
    w.set_size(1340, 820, WEBVIEW_HINT_NONE);

    w.bind("cpp_start_session", [&](const std::string& req) -> std::string {
        auto arr = nlohmann::json::parse(req);
        return bridge.start_session(arr[0].get<std::string>());
    });

    w.bind("cpp_submit_move", [&](const std::string& req) -> std::string {
        auto arr = nlohmann::json::parse(req);
        return bridge.submit_move(arr[0].get<std::string>());
    });

    w.bind("cpp_ai_lifeline", [&](const std::string& req) -> std::string {
        auto arr = nlohmann::json::parse(req);
        return bridge.use_ai_lifeline(arr[0].get<std::string>());
    });

    w.bind("cpp_jump_history", [&](const std::string& req) -> std::string {
        auto arr = nlohmann::json::parse(req);
        return bridge.jump_to_history(arr[0].get<std::string>());
    });

    fs::path htmlPath = exeDir / "web" / "index.html";
    std::string url = "file:///" + htmlPath.generic_string();
    w.navigate(url);
    w.run();
    return 0;
}
