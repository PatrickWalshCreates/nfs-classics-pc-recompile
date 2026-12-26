/* SPDX-License-Identifier: GPL-3.0-or-later
 * The launcher's window on Windows 10 and 11: the screens of launcher/ui in Windows' own web view (WebView2), and what
 * they ask for (launcher/README.md). The work is done by the kit beside it: mac/launcher_copy.py says what a file is,
 * win/install.py builds a game. Beside the program: kit\, ui\, WebView2Loader.dll. */
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <ole2.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <tlhelp32.h>
#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <thread>
#include <vector>
#include "webview2.h"

typedef std::wstring W;
static const wchar_t *const kName = L"Need for Speed Classics", *const kIds[] = { L"nfs1", L"nfs2", L"nfs3", L"nfs4", L"nfs5" };
enum { WM_RUN = WM_APP + 1, WM_AGAIN, TIMER_PROGRESS = 1 };

static HWND g_window;
static WvController *g_controller;
static WvView *g_view;
static W g_here, g_root;                        /* the program's folder; %LOCALAPPDATA%\Need for Speed Classics PC */
static std::map<W, W> g_titles;                 /* game id -> its folder's and program's name */
static HANDLE g_job;                            /* the running build: everything it starts, null none */
static bool g_stopping;
static int g_asked;                             /* the newest file being looked at */
static W g_stage, g_line, g_game;

/* ---------------------------------------------------------------- text, files */
static W wide(const std::string &s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    W w((size_t)n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
static W quoted(const W &s) {                   /* a JSON string */
    W o = L"\"";
    for (wchar_t c : s) {
        if (c == L'"' || c == L'\\') { o += L'\\'; o += c; }
        else if (c < 32) { wchar_t b[8]; swprintf(b, 8, L"\\u%04x", c); o += b; }
        else o += c;
    }
    return o + L"\"";
}
static std::string slurp(const W &path) {
    std::string s;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return s;
    char b[8192];
    DWORD n;
    while (ReadFile(f, b, sizeof b, &n, nullptr) && n) s.append(b, n);
    CloseHandle(f);
    return s;
}
static bool exists(const W &path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
static W env(const wchar_t *name) {
    wchar_t b[32768];
    DWORD n = GetEnvironmentVariableW(name, b, 32768);
    return W(b, n < 32768 ? n : 0);
}
/* one flat JSON object: its strings, numbers and words, each as text; what is nested is passed over */
static std::map<W, W> parse(const W &s) {
    std::map<W, W> out;
    size_t i = 0;
    int depth = 0;
    W key;
    bool value = false;
    while (i < s.size()) {
        wchar_t c = s[i];
        if (c == L'"') {
            W t;
            for (i++; i < s.size() && s[i] != L'"'; i++) {
                if (s[i] != L'\\') { t += s[i]; continue; }
                if (++i >= s.size()) break;
                switch (s[i]) {
                case L'n': t += L'\n'; break;
                case L't': t += L'\t'; break;
                case L'r': t += L'\r'; break;
                case L'b': case L'f': break;
                case L'u': t += (wchar_t)wcstoul(s.substr(i + 1, 4).c_str(), nullptr, 16); i += 4; break;
                default: t += s[i];
                }
            }
            i++;
            if (depth == 1) { if (value) { out.emplace(key, t); value = false; } else key = t; }
        } else if (c == L'{' || c == L'[') { depth++; i++; }
        else if (c == L'}' || c == L']') { depth--; i++; if (depth == 1) value = false; }
        else if (c == L':') { if (depth == 1) value = true; i++; }
        else if (c == L',' || iswspace(c)) i++;
        else {
            size_t j = i;
            while (j < s.size() && !wcschr(L",}] \t\r\n", s[j])) j++;
            if (depth == 1 && value) { out.emplace(key, s.substr(i, j - i)); value = false; }
            i = j;
        }
    }
    return out;
}

/* ---------------------------------------------------------------- where things are */
static W kit(const wchar_t *p) { return g_here + L"\\kit\\" + p; }
static W work(const wchar_t *p) { return g_root + L"\\Installer\\" + p; }
static W home(const W &game) { return g_root + L"\\" + g_titles[game]; }
static W program(const W &game) { return home(game) + L"\\" + g_titles[game] + L".exe"; }
static W ini() { return work(L"launcher.ini"); }
static W setting(const wchar_t *section, const W &key) {
    wchar_t b[512];
    GetPrivateProfileStringW(section, key.c_str(), L"", b, 512, ini().c_str());
    return b;
}
static void set(const wchar_t *section, const W &key, const W &v) { WritePrivateProfileStringW(section, key.c_str(), v.c_str(), ini().c_str()); }

/* logs\launcher.log: how the window came up, for when it did not */
static void note(const char *what, HRESULT hr = S_OK) {
    HANDLE f = CreateFileW(work(L"logs\\launcher.log").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    char b[300];
    DWORD n = (DWORD)snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d %s: %08lx\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, what,
                              (unsigned long)hr);
    WriteFile(f, b, std::min(n, (DWORD)sizeof b - 1), &n, nullptr);
    CloseHandle(f);
}

/* ---------------------------------------------------------------- to the page */
static void send(const W &json) { if (g_view) g_view->PostWebMessageAsJson(json.c_str()); }
static void failed(const W &text, const W &game) {
    send(L"{\"type\":\"failed\",\"error\":" + quoted(text) + L",\"game\":" + quoted(game) + L"}");
}
static std::vector<W> running() {
    std::vector<W> out;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e = {};
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW(s, &e); ok; ok = Process32NextW(s, &e))
        for (auto &t : g_titles)
            if (!lstrcmpiW(e.szExeFile, (t.second + L".exe").c_str())) out.push_back(t.first);
    CloseHandle(s);
    return out;
}
/* built from other sources than this app's kit holds */
static bool old(const W &game) {
    std::string has = slurp(home(game) + L"\\build.txt"), now = slurp(kit((L"games\\" + game + L"\\build.txt").c_str()));
    return exists(program(game)) && !now.empty() && has != now;
}
static void state() {
    std::vector<W> now = running();
    W games;
    for (const wchar_t *g : kIds) {
        W played = setting(L"played", g);
        games += (games.empty() ? L"" : L",") + quoted(g) + L":{\"installed\":" + (exists(program(g)) ? L"true" : L"false") + L",\"old\":" + (old(g) ? L"true" : L"false") + L",\"running\":" +
                 (std::find(now.begin(), now.end(), W(g)) != now.end() ? L"true" : L"false") + L",\"played\":" + (played.empty() ? L"0" : played) + L"}";
    }
    std::string v = slurp(kit(L"VERSION"));
    while (!v.empty() && isspace((unsigned char)v.back())) v.pop_back();
    send(L"{\"type\":\"state\",\"games\":{" + games + L"},\"tools\":true,\"version\":" + quoted(wide(v)) + L",\"selected\":" +
         quoted(setting(L"launcher", L"selected")) + L"}");
}

/* ---------------------------------------------------------------- the kit's scripts */
typedef std::function<void(DWORD status, std::string out)> Done;
static void later(std::function<void()> f) { PostMessageW(g_window, WM_RUN, 0, (LPARAM) new std::function<void()>(std::move(f))); }
static W arg(const W &a) {                      /* one argument, quoted as the C library reads it */
    W o = L"\"";
    size_t slashes = 0;
    for (wchar_t c : a) {
        if (c == L'\\') { slashes++; continue; }
        o.append(c == L'"' ? 2 * slashes + 1 : slashes, L'\\');
        slashes = 0;
        o += c;
    }
    o.append(2 * slashes, L'\\');
    return o + L"\"";
}
/* runs a script with the kit's Python, without a window; done gets its exit code and what it printed. A job can be ended
 * with everything the script started. */
static bool script(const wchar_t *path, const std::vector<W> &args, HANDLE job, Done done) {
    W line = arg(kit(L"python\\python.exe")) + L" -X utf8 " + arg(kit(L"win\\run.py")) + L" " + arg(kit(path));
    for (const W &a : args) line += L" " + arg(a);
    SECURITY_ATTRIBUTES sa = { sizeof sa, nullptr, TRUE };
    HANDLE in, out;
    if (!CreatePipe(&in, &out, &sa, 0)) return false;
    SetHandleInformation(in, HANDLE_FLAG_INHERIT, 0);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, 3, &sa, OPEN_EXISTING, 0, nullptr);
    STARTUPINFOW si = {};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = si.hStdError = nul;
    si.hStdOutput = out;
    PROCESS_INFORMATION pi;
    BOOL ok = CreateProcessW(kit(L"python\\python.exe").c_str(), &line[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr,
                             g_here.c_str(), &si, &pi);
    CloseHandle(out);
    CloseHandle(nul);
    if (!ok) { CloseHandle(in); return false; }
    if (job) AssignProcessToJobObject(job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    std::thread([=] {
        std::string text;
        char b[4096];
        DWORD n, status = 1;
        while (ReadFile(in, b, sizeof b, &n, nullptr) && n) text.append(b, n);
        CloseHandle(in);
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &status);
        CloseHandle(pi.hProcess);
        later([=] { done(status, text); });
    }).detach();
    return true;
}

/* ---- a file or folder from the player */
static void look(const W &path) {
    if (g_job) return;
    int mine = ++g_asked;
    send(L"{\"type\":\"checking\",\"path\":" + quoted(path) + L"}");
    bool ok = script(L"mac\\launcher_copy.py", { L"identify", path }, nullptr, [=](DWORD, std::string out) {
        if (mine != g_asked) return;
        size_t at = out.find('{');              /* the script's answer, with what the page needs besides */
        if (at == std::string::npos) { failed(L"That file could not be read.", L""); return; }
        while (isspace((unsigned char)out.back())) out.pop_back();
        send(L"{\"type\":\"identified\",\"path\":" + quoted(path) + L"," + wide(out.substr(at + 1)));
    });
    if (!ok) failed(L"The launcher's own files are not complete. Install it again.", L"");
}
static void pick(std::map<W, W> m) {
    if (g_job) return;
    bool folder = m[L"folder"] == L"true";
    IFileOpenDialog *d = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, (void **)&d))) return;
    DWORD o = 0;
    d->GetOptions(&o);
    d->SetOptions(o | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | (folder ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST));
    COMDLG_FILTERSPEC types[] = { { L"Disc images and patches", L"*.iso;*.mdf;*.cue;*.bin;*.img;*.zip;*.7z" }, { L"All files", L"*.*" } };
    if (!folder) d->SetFileTypes(2, types);
    d->SetTitle(m.count(L"cdFor") ? L"Choose the game's disc image" : folder ? L"Choose the game's folder, or the drive with the CD"
                                                                            : L"Choose a disc image or a patch");
    W path;
    IShellItem *item = nullptr;
    wchar_t *p = nullptr;
    if (SUCCEEDED(d->Show(g_window)) && SUCCEEDED(d->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p))) path = p;
    CoTaskMemFree(p);
    if (item) item->Release();
    d->Release();
    if (path.empty()) return;
    if (m.count(L"cdFor"))
        send(L"{\"type\":\"cd\",\"src\":" + quoted(m[L"cdFor"]) + L",\"path\":" + quoted(path) + L",\"game\":" + quoted(m[L"game"]) + L"}");
    else look(path);
}

/* ---- building */
static W line_file() { return work(g_stage == L"prepare" ? L"build\\prepare.txt" : L"build\\progress.txt"); }
static W last_line() {
    std::string all = slurp(line_file());
    while (!all.empty() && isspace((unsigned char)all.back())) all.pop_back();
    size_t at = all.rfind('\n');
    return wide(at == std::string::npos ? all : all.substr(at + 1));
}
static void progress() {
    W line = last_line();
    if (line.empty() || line == g_line) return;
    g_line = line;
    size_t sp = line.find(L' ');
    W text = sp == W::npos ? L"" : line.substr(sp + 1);
    if (!text.compare(0, 5, L"ERROR")) return;
    send(L"{\"type\":\"progress\",\"stage\":" + quoted(g_stage) + L",\"pct\":" + std::to_wstring(_wtoi(line.c_str())) + L",\"text\":" + quoted(text) + L"}");
}
static void remove_folder(const W &path) {
    if (!exists(path)) return;
    W p = path + W(1, 0);                       /* the list ends with an empty name */
    SHFILEOPSTRUCTW op = {};
    op.wFunc = FO_DELETE;
    op.pFrom = p.c_str();
    op.fFlags = FOF_NO_UI;
    SHFileOperationW(&op);
}
static void shortcut(const W &game) {           /* in the Start menu */
    wchar_t *menu = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_Programs, KF_FLAG_CREATE, nullptr, &menu))) return;
    W dir = W(menu) + L"\\" + kName;
    CoTaskMemFree(menu);
    CreateDirectoryW(dir.c_str(), nullptr);
    IShellLinkW *l = nullptr;
    IPersistFile *f = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void **)&l))) return;
    l->SetPath(program(game).c_str());
    l->SetWorkingDirectory(home(game).c_str());
    if (SUCCEEDED(l->QueryInterface(IID_IPersistFile, (void **)&f))) {
        f->Save((dir + L"\\" + g_titles[game] + L".lnk").c_str(), TRUE);
        f->Release();
    }
    l->Release();
}
static void ended(DWORD status) {
    progress();
    KillTimer(g_window, TIMER_PROGRESS);
    if (g_job) { TerminateJobObject(g_job, 1); CloseHandle(g_job); g_job = nullptr; }
    remove_folder(work(L"build\\prepared"));
    W error;
    if (status) {
        /* the half-made copy and program; what is installed is only replaced by a finished build */
        remove_folder(home(g_game) + L"\\game.new");
        remove_folder(work(L"build\\game"));
        DeleteFileW((program(g_game) + L".new").c_str());
        W line = last_line();
        size_t at = line.find(L"ERROR: ");
        if (at != W::npos) error = line.substr(at + 7);
    } else shortcut(g_game);
    state();
    send(L"{\"type\":\"done\",\"ok\":" + W(status ? L"false" : L"true") + L",\"error\":" + quoted(error) + L"}");
    if (!status && GetForegroundWindow() != g_window) FlashWindow(g_window, TRUE);
}
static void build(const std::vector<W> &args) {
    g_stage = L"install";
    if (!script(L"win\\install.py", args, g_job, [](DWORD status, std::string) { ended(status); })) ended(1);
}
static void install(std::map<W, W> m) {
    g_game = m[L"game"];
    if (g_job || !g_titles.count(g_game)) return;
    g_asked++;
    g_stopping = false;
    g_line.clear();
    g_job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim = {};
    lim.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;      /* the launcher ends: its build too */
    SetInformationJobObject(g_job, JobObjectExtendedLimitInformation, &lim, sizeof lim);
    SHCreateDirectoryExW(nullptr, work(L"build").c_str(), nullptr);
    DeleteFileW(work(L"build\\progress.txt").c_str());
    DeleteFileW(work(L"build\\prepare.txt").c_str());
    SetTimer(g_window, TIMER_PROGRESS, 300, nullptr);
    if (m.count(L"patch")) {                    /* a disc and its patch: put together first */
        W folder = work(L"build\\prepared");
        g_stage = L"prepare";
        if (!script(L"mac\\launcher_copy.py", { L"prepare", g_game, m[L"disc"], m[L"patch"], folder, work(L"build\\prepare.txt") }, g_job,
                    [=](DWORD status, std::string) {
                        if (status || g_stopping) ended(status ? status : 1);
                        else build({ L"--src", folder });
                    })) ended(1);
        return;
    }
    std::vector<W> args;
    if (m[L"rebuild"] == L"true") args = { L"--rebuild", g_game };
    else args = { L"--src", m[L"src"] };
    if (m.count(L"cd")) { args.push_back(L"--cd"); args.push_back(m[L"cd"]); }
    build(args);
}
static void stop() {
    if (!g_job) return;
    g_stopping = true;
    TerminateJobObject(g_job, 1);
}

/* ---- playing */
static void play(const W &game) {
    if (!g_titles.count(game) || !exists(program(game))) { state(); return; }
    for (const W &g : running())
        if (g == game) {                        /* back to the game that is open */
            HWND w = FindWindowW(nullptr, nullptr);
            for (; w; w = GetWindow(w, GW_HWNDNEXT)) {
                DWORD pid = 0;
                wchar_t path[MAX_PATH] = L"";
                DWORD n = MAX_PATH;
                GetWindowThreadProcessId(w, &pid);
                if (!IsWindowVisible(w)) continue;
                HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
                BOOL ok = p && QueryFullProcessImageNameW(p, 0, path, &n);
                if (p) CloseHandle(p);
                if (ok && !lstrcmpiW(path, program(game).c_str())) { ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); return; }
            }
            return;
        }
    W line = arg(program(game));
    STARTUPINFOW si = {};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(program(game).c_str(), &line[0], nullptr, nullptr, FALSE, 0, nullptr, home(game).c_str(), &si, &pi)) {
        wchar_t *text = nullptr;
        FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, GetLastError(), 0,
                       (LPWSTR)&text, 0, nullptr);
        failed(text ? text : L"Windows could not start it.", game);
        LocalFree(text);
        return;
    }
    AllowSetForegroundWindow(pi.dwProcessId);
    CloseHandle(pi.hThread);
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    set(L"played", game, std::to_wstring((((unsigned long long)ft.dwHighDateTime << 32 | ft.dwLowDateTime) - 116444736000000000ull) / 10000000ull));
    state();
    HANDLE p = pi.hProcess;
    std::thread([p] { WaitForSingleObject(p, INFINITE); CloseHandle(p); later([] { state(); }); }).detach();
}
static void reveal(const W &what, const W &game) {
    W path;
    bool inside = false;                        /* open the folder itself */
    if (what == L"app") path = program(game);
    else if (what == L"log") path = work(L"logs\\install.log");
    else if (what == L"licenses") { path = kit(L"licenses"); inside = true; }
    else if (what == L"saves" && g_titles.count(game)) {
        path = home(game) + L"\\save";
        if (!exists(path)) path = home(game);
        inside = true;
    }
    if (path.empty() || !exists(path)) { failed(L"There's nothing there yet.", game); return; }
    if (inside) { ShellExecuteW(g_window, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL); return; }
    PIDLIST_ABSOLUTE id = ILCreateFromPathW(path.c_str());
    if (id) { SHOpenFolderAndSelectItems(id, 0, nullptr, 0); ILFree(id); }
}
static void open_link(const W &url) {
    for (const wchar_t *site : { L"https://veg.by/", L"https://community.pcgamingwiki.com/", L"https://github.com/" })
        if (!url.compare(0, wcslen(site), site)) ShellExecuteW(g_window, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

/* ---------------------------------------------------------------- files dropped on the window
 * The web view is other programs' windows inside this one: it is told to take no files, and this target is put on it. */
struct DropTarget final : IDropTarget {
    static W file(IDataObject *o) {
        FORMATETC f = { CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
        STGMEDIUM m;
        W path;
        if (FAILED(o->GetData(&f, &m))) return path;
        HDROP d = (HDROP)m.hGlobal;
        path.resize(DragQueryFileW(d, 0, nullptr, 0) + 1);
        path.resize(DragQueryFileW(d, 0, &path[0], (UINT)path.size()));
        ReleaseStgMedium(&m);
        return path;
    }
    bool ours = false;
    static void over(bool on) { send(W(L"{\"type\":\"over\",\"on\":") + (on ? L"true}" : L"false}")); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override {
        if (id != IID_IUnknown && id != IID_IDropTarget) { *out = nullptr; return E_NOINTERFACE; }
        *out = this;
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }                         /* one, for the whole run */
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject *o, DWORD, POINTL, DWORD *effect) override {
        ours = !g_job && !file(o).empty();
        *effect = ours ? DROPEFFECT_COPY : DROPEFFECT_NONE;
        if (ours) over(true);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL, DWORD *effect) override { *effect = ours ? DROPEFFECT_COPY : DROPEFFECT_NONE; return S_OK; }
    HRESULT STDMETHODCALLTYPE DragLeave() override { if (ours) over(false); return S_OK; }
    HRESULT STDMETHODCALLTYPE Drop(IDataObject *o, DWORD, POINTL, DWORD *effect) override {
        *effect = ours ? DROPEFFECT_COPY : DROPEFFECT_NONE;
        if (!ours) return S_OK;
        over(false);
        W path = file(o);
        if (!path.empty()) later([path] { look(path); });
        return S_OK;
    }
};
static DropTarget g_drop;
static BOOL CALLBACK take_drops(HWND w, LPARAM) {
    RevokeDragDrop(w);
    RegisterDragDrop(w, &g_drop);
    return TRUE;
}

/* ---------------------------------------------------------------- from the page */
static void message(const W &json) {
    std::map<W, W> m = parse(json);
    W cmd = m[L"cmd"], game = m.count(L"game") && m[L"game"] != L"null" ? m[L"game"] : L"";
    if (cmd == L"ready") {
        note("page ready");
        take_drops(g_window, 0);
        EnumChildWindows(g_window, take_drops, 0);
        state();
    }
    else if (cmd == L"selected") set(L"launcher", L"selected", game);
    else if (cmd == L"pick") later([m] { pick(m); });                /* a dialog must not run inside the page's call */
    else if (cmd == L"install") install(m);
    else if (cmd == L"stop") stop();
    else if (cmd == L"play") play(game);
    else if (cmd == L"reveal") reveal(m[L"what"], game);
    else if (cmd == L"open") open_link(m[L"url"]);
}

/* ---------------------------------------------------------------- the window */
static void fit() {
    if (!g_controller) return;
    RECT r;
    GetClientRect(g_window, &r);
    g_controller->put_Bounds(r);
}
static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_RUN: { auto *f = (std::function<void()> *)lp; (*f)(); delete f; return 0; }
    case WM_AGAIN: if (IsIconic(w)) ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); return 0;
    case WM_TIMER: if (wp == TIMER_PROGRESS && g_job) progress(); return 0;
    case WM_SIZE:
        if (g_controller) g_controller->put_IsVisible(wp != SIZE_MINIMIZED);
        fit();
        return 0;
    case WM_MOVE: if (g_controller) g_controller->NotifyParentWindowPositionChanged(); return 0;
    case WM_SETFOCUS: if (g_controller) g_controller->MoveFocus(0); return 0;
    case WM_ACTIVATE: if (LOWORD(wp) != WA_INACTIVE) state(); break;
    case WM_DPICHANGED: {
        const RECT *r = (const RECT *)lp;
        SetWindowPos(w, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        UINT dpi = GetDpiForWindow(w);
        ((MINMAXINFO *)lp)->ptMinTrackSize = { MulDiv(980, (int)dpi, 96), MulDiv(660, (int)dpi, 96) };
        return 0;
    }
    case WM_ERASEBKGND: {
        RECT r;
        GetClientRect(w, &r);
        static HBRUSH dark = CreateSolidBrush(RGB(12, 14, 16));
        FillRect((HDC)wp, &r, dark);
        return 1;
    }
    case WM_CLOSE:
        if (g_job && MessageBoxW(w, L"A game is still being built. Closing the launcher stops it; you can start it again later.\n\nClose it?", kName,
                                 MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return 0;
        {
            WINDOWPLACEMENT p = {};
            p.length = sizeof p;
            GetWindowPlacement(w, &p);
            WritePrivateProfileStructW(L"launcher", L"window", &p, sizeof p, ini().c_str());
        }
        if (g_job) {
            stop();
            CloseHandle(g_job);
            g_job = nullptr;
            Sleep(300);                         /* its programs let go of their files */
            remove_folder(home(g_game) + L"\\game.new");
            remove_folder(work(L"build\\prepared"));
            remove_folder(work(L"build\\game"));
        }
        if (g_controller) g_controller->Close();
        DestroyWindow(w);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static void no_web_view() {
    if (MessageBoxW(g_window, L"The launcher needs Microsoft Edge WebView2, a part of Windows that is missing on this PC. It's free, from Microsoft.\n\n"
                              L"Open the download page? Choose \"Evergreen Bootstrapper\", then start the launcher again.",
                    kName, MB_OKCANCEL | MB_ICONINFORMATION) == IDOK)
        ShellExecuteW(nullptr, L"open", L"https://developer.microsoft.com/microsoft-edge/webview2/#download", nullptr, nullptr, SW_SHOWNORMAL);
    DestroyWindow(g_window);
}
static W page_url() {                           /* file:///C:/.../ui/index.html, escaped */
    W out = L"file:///";
    for (wchar_t c : g_here + L"\\ui\\index.html") {
        if (c == L'\\') out += L'/';
        else if (c == L' ') out += L"%20";
        else if (c == L'%') out += L"%25";
        else if (c == L'#') out += L"%23";
        else if (c == L'?') out += L"%3F";
        else out += c;
    }
    return out;
}
static HRESULT made(HRESULT hr, WvController *c) {
    note("web view", hr);
    if (!c) { later(no_web_view); return S_OK; }
    c->AddRef();
    g_controller = c;
    c->get_CoreWebView2(&g_view);
    WvController4 *c4 = nullptr;
    if (SUCCEEDED(c->QueryInterface(kController4, (void **)&c4)) && c4) {
        c4->put_DefaultBackgroundColor({ 255, 12, 14, 16 });
        c4->put_AllowExternalDrop(FALSE);
        c4->Release();
    }
    WvSettings *s = nullptr;
    if (SUCCEEDED(g_view->get_Settings(&s)) && s) {
        s->put_IsStatusBarEnabled(FALSE);
        s->put_AreDevToolsEnabled(FALSE);
        s->put_AreDefaultContextMenusEnabled(FALSE);
        s->put_IsZoomControlEnabled(FALSE);
        s->Release();
    }
    WvToken t;
    g_view->add_WebMessageReceived(wv_handler(kOnMessage, [](void *, void *a) -> HRESULT {
        wchar_t *json = nullptr;
        if (SUCCEEDED(((WvMessageArgs *)a)->get_WebMessageAsJson(&json)) && json) message(json);
        CoTaskMemFree(json);
        return S_OK;
    }), &t);
    g_view->add_NavigationStarting(wv_handler(kOnNavigation, [](void *, void *a) -> HRESULT {      /* only the launcher's own page */
        wchar_t *uri = nullptr;
        ((WvNavigationArgs *)a)->get_Uri(&uri);
        if (!uri || _wcsnicmp(uri, L"file:///", 8)) ((WvNavigationArgs *)a)->put_Cancel(TRUE);
        CoTaskMemFree(uri);
        return S_OK;
    }), &t);
    fit();
    note("navigate", g_view->Navigate(page_url().c_str()));
    c->MoveFocus(0);
    return S_OK;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int show) {
    CreateMutexW(nullptr, FALSE, L"Local\\NeedForSpeedClassicsLauncher");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND other = FindWindowW(L"NfsClassicsLauncher", nullptr);
        if (other) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(other, WM_AGAIN, 0, 0); }
        return 0;
    }
    OleInitialize(nullptr);
    wchar_t path[32768];
    GetModuleFileNameW(nullptr, path, 32768);
    g_here = path;
    g_here.resize(g_here.rfind(L'\\'));
    g_root = env(L"NFSPC_ROOT");                /* a test's own folder */
    if (g_root.empty()) g_root = env(L"LOCALAPPDATA") + L"\\Need for Speed Classics PC";
    SHCreateDirectoryExW(nullptr, work(L"logs").c_str(), nullptr);
    DeleteFileW(work(L"logs\\launcher.log").c_str());
    for (const wchar_t *g : kIds) {
        W t = parse(wide(slurp(kit((W(L"games\\") + g + L"\\game.json").c_str()))))[L"title"];
        t.erase(std::remove_if(t.begin(), t.end(), [](wchar_t c) { return wcschr(L"<>:\"/\\|?*", c) != nullptr; }), t.end());
        if (!t.empty()) g_titles[g] = t;
    }

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"NfsClassicsLauncher";
    RegisterClassExW(&wc);
    UINT dpi = GetDpiForSystem();
    RECT area = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    int width = std::min(MulDiv(1296, (int)dpi, 96), (int)(area.right - area.left)), height = std::min(MulDiv(839, (int)dpi, 96), (int)(area.bottom - area.top));
    g_window = CreateWindowExW(0, wc.lpszClassName, kName, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, area.left + (area.right - area.left - width) / 2,
                               area.top + (area.bottom - area.top - height) / 2, width, height, nullptr, nullptr, inst, nullptr);
    BOOL dark = TRUE;
    COLORREF bar = RGB(12, 14, 16);
    DwmSetWindowAttribute(g_window, 20, &dark, sizeof dark);         /* a dark title bar; its color on Windows 11 */
    DwmSetWindowAttribute(g_window, 35, &bar, sizeof bar);
    WINDOWPLACEMENT p = {};
    if (GetPrivateProfileStructW(L"launcher", L"window", &p, sizeof p, ini().c_str()) && p.length == sizeof p &&
        MonitorFromRect(&p.rcNormalPosition, MONITOR_DEFAULTTONULL)) {
        p.showCmd = p.showCmd == SW_SHOWMAXIMIZED ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
        SetWindowPlacement(g_window, &p);
    } else ShowWindow(g_window, show);
    UpdateWindow(g_window);

    HMODULE loader = LoadLibraryW((g_here + L"\\WebView2Loader.dll").c_str());
    WvCreate create = loader ? (WvCreate)(void *)GetProcAddress(loader, "CreateCoreWebView2EnvironmentWithOptions") : nullptr;
    HRESULT hr = create ? create(nullptr, work(L"WebView2").c_str(), nullptr, wv_handler(kOnEnvironment, [](void *hr, void *e) -> HRESULT {
        note("environment", (HRESULT)(LONG_PTR)hr);
        if (!e) { later(no_web_view); return S_OK; }
        return ((WvEnvironment *)e)->CreateCoreWebView2Controller(g_window, wv_handler(kOnController, [](void *hr, void *c) -> HRESULT { return made((HRESULT)(LONG_PTR)hr, (WvController *)c); }));
    })) : E_FAIL;
    note(loader ? "started" : "no WebView2Loader.dll", hr);
    if (FAILED(hr)) later(no_web_view);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}
