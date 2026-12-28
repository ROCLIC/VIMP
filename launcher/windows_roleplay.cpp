// ROCLIC
#include "launcher/windows_roleplay.hpp"
#include "launcher/release.hpp"
#include "engine/protocol/protocol.hpp"
#include <vector>

namespace vimp {
namespace {
using namespace release;
constexpr auto manifest = "sdk/nui/windows-x64/launcher.json";

void plain(const fs::path &path) {
    const auto flags = GetFileAttributesW(path.c_str());
    require(flags != INVALID_FILE_ATTRIBUTES && !(flags & FILE_ATTRIBUTE_REPARSE_POINT), "link");
}

void verify_tree(const fs::path &root, const fs::path &folder, const Json &files) {
    plain(root / folder);
    std::size_t seen = 0;
    const auto prefix = folder.generic_string() + "/";
    for (const auto &entry : fs::recursive_directory_iterator(root / folder)) {
        plain(entry.path());
        if (!entry.is_directory()) {
            const auto key = entry.path().lexically_relative(root).generic_string();
            require(digest(entry.path()) == files.at(key).get<std::string>(), "portable file");
            ++seen;
        }
    }
    std::size_t expected = 0;
    for (const auto &[name, value] : files.items())
        if (name.starts_with(prefix))
            ++expected;
    require(seen && seen == expected, "incomplete portable installation");
}

fs::path checked_python(const fs::path &root, bool demo) {
    for (const auto *folder : {".", "bin", "sdk", "sdk/nui", "sdk/nui/windows-x64", "examples",
                               "examples/roleplay", "examples/roleplay/client", "examples/roleplay/client/rp"})
        plain(root / folder);
    plain(root / manifest);
    const auto config = Json::parse(read(root / manifest, 16384));
    const auto encoded = config.at("python").get<std::string>();
    const bool portable = encoded == "runtime/python.exe";
    require(portable || !demo, "portable demo required");
    const fs::path python = portable ? root / "runtime/python.exe" :
        fs::path(std::u8string(encoded.begin(), encoded.end()));
    require(python.is_absolute() && python.root_name().native().size() == 2 &&
            python.filename() == "python.exe" && encoded.find('\0') == std::string::npos &&
            encoded.find('"') == std::string::npos, "interpreter");
    const auto &files = config.at("files");
    if (portable) {
        verify_tree(root, "runtime", files);
        verify_tree(root, "examples/roleplay/resources", files);
        plain(root / "services");
        for (const auto *name : {"bin/vimp-server.exe", "sdk/roleplay_demo.py", "services/game_invite.py",
                                 "services/status_file.py", "services/private_file.py"}) {
            plain(root / name);
            require(digest(root / name) == files.at(name).get<std::string>(), "portable demo");
        }
    }
    plain(python);
    require(digest(python) == files.at("python").get<std::string>(), "interpreter");
    for (const auto *name : {"bin/vimp-client.exe", "bin/vimp-resource.exe", "sdk/nui_preview.py",
                             "sdk/nui/bridge.js", "sdk/nui/windows.js", "sdk/nui/windows-x64/vimp-window.exe",
                             "sdk/nui/windows-x64/Microsoft.Web.WebView2.Core.dll",
                             "sdk/nui/windows-x64/Microsoft.Web.WebView2.WinForms.dll",
                             "sdk/nui/windows-x64/WebView2Loader.dll", "examples/roleplay/client/rp/resource.json",
                             "examples/roleplay/client/rp/app.js", "examples/roleplay/client/rp/theme.css",
                             "examples/roleplay/client/rp/client.lua", "examples/roleplay/client/rp/index.html"}) {
        plain(root / name);
        require(digest(root / name) == files.at(name).get<std::string>(), "roleplay file");
    }
    // The client scans every sibling resource in this directory.
    for (const auto &item : fs::directory_iterator(root / "examples/roleplay/client"))
        require(item.path().filename() == "rp", "unexpected resource");
    return python;
}

struct Attributes {
    std::vector<unsigned char> storage;
    LPPROC_THREAD_ATTRIBUTE_LIST list{};
    Attributes() {
        SIZE_T size = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
        storage.resize(size);
        list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
        require(InitializeProcThreadAttributeList(list, 1, 0, &size) != FALSE, "attributes");
    }
    ~Attributes() { DeleteProcThreadAttributeList(list); }
    Attributes(const Attributes &) = delete;
    Attributes &operator=(const Attributes &) = delete;
};
} // namespace

bool RoleplayWindow::configured(const fs::path &bin) {
    std::error_code error;
    return bin.filename() == "bin" && bin.parent_path().filename() != ".vimp-updates" &&
           fs::is_regular_file(bin.parent_path() / manifest, error);
}

// ROCLIC
HANDLE RoleplayWindow::start(const fs::path &bin, const std::wstring &port,
                             const std::wstring &account, const std::wstring &metrics,
                             const std::wstring &invitation, bool demo) {
    require(!active() && configured(bin), "local window");
    if (demo)
        require(port.empty() && account.empty() && invitation.empty(), "isolated demo");
    else
        require(invitation.size() == protocol::join_ticket_size && !account.empty() &&
                account.size() <= 32, "linked account");
    const auto root = bin.parent_path();
    const auto python = checked_python(root, demo);
    auto command = L"\"" + python.native() + L"\" -I -S -B sdk/nui_preview.py --bridge"
        L" --tool bin/vimp-resource.exe --client bin/vimp-client.exe"
        L" --window sdk/nui/windows-x64/vimp-window.exe examples/roleplay/client/rp --port " +
        port + L" --launcher-rtt " + metrics;

    if (demo)
        command = L"\"" + python.native() + L"\" -I -S -B sdk/roleplay_demo.py " + metrics;

    Handle job(CreateJobObjectW(nullptr, nullptr));
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    require(job && SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation,
                                            &limits, sizeof(limits)), "job");
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE reader{}, writer{};
    require(CreatePipe(&reader, &writer, &security, 0) != FALSE, "pipe");
    Handle input(reader), output(writer);
    require(SetHandleInformation(writer, HANDLE_FLAG_INHERIT, 0) != FALSE, "inherit");
    auto sink = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            &security, OPEN_EXISTING, 0, nullptr);
    require(sink != INVALID_HANDLE_VALUE, "output");
    Handle discard(sink);
    Attributes attributes;
    HANDLE inherited[]{reader, sink};
    require(UpdateProcThreadAttribute(attributes.list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                      inherited, sizeof(inherited), nullptr, nullptr) != FALSE, "handles");
    STARTUPINFOEXW startup{};
    startup.lpAttributeList = attributes.list;
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = reader;
    startup.StartupInfo.hStdOutput = startup.StartupInfo.hStdError = sink;
    PROCESS_INFORMATION process{};
    require(CreateProcessW(python.c_str(), command.data(), nullptr, nullptr, TRUE,
                           CREATE_SUSPENDED | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
                           nullptr, root.c_str(), &startup.StartupInfo, &process) != FALSE, "supervisor");
    Handle child(process.hProcess), thread(process.hThread);
    if (!AssignProcessToJobObject(job.get(), child.get())) {
        TerminateProcess(child.get(), 1);
        throw std::runtime_error("Unable to contain supervisor");
    }
    std::array<char, protocol::join_ticket_size + 34> data{};
    DWORD size = 0, sent = 0;
    for (const auto c : invitation)
        data[size++] = static_cast<char>(c);
    data[size++] = '\n';
    for (const auto c : account)
        data[size++] = static_cast<char>(c);
    data[size++] = '\n';
    const auto written = WriteFile(writer, data.data(), size, &sent, nullptr);
    SecureZeroMemory(data.data(), data.size());
    require(written && sent == size && ResumeThread(thread.get()) != DWORD(-1), "handoff");
    job_ = std::move(job);
    input_ = std::move(output);
    return child.release();
}

void RoleplayWindow::stop() {
    if (input_) {
        input_.reset();
        deadline_ = Clock::now() + std::chrono::seconds(20);
    }
}

void RoleplayWindow::poll() {
    if (active() && !input_ && Clock::now() >= deadline_)
        TerminateJobObject(job_.get(), 1);
}

void RoleplayWindow::reset() {
    input_.reset();
    job_.reset();
}
} // namespace vimp
// ROCLIC
