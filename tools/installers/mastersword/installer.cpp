// MasterSword Setup: the Windows installer and uninstaller for MasterSword (The Legend of Zelda: Ocarina of Time PC).
//
// Native MSVC standalone static installer (/MT, CFG, ASLR/DEP/HighEntropyVA, PE checksum):
// SDL3 (static) + Dear ImGui + zstd self-extractor with the MasterSword Obsidian & Triforce Gold theme,
// Win32 RCDATA icon/emblem/Roboto font, clean in-place upgrade support, and MoveFileExW self-delete.
//
// Test hooks:
//   MASTERSWORD_SETUP_SHOT=<frame>:<page>  saves PNG screenshot to MASTERSWORD_SETUP_SHOT_OUT and exits
//                                          (pages: welcome, folder, copy, done, uninstall)
//   MASTERSWORD_SETUP_DIR=<folder>         pre-fills install folder
//   MASTERSWORD_SETUP_AUTO=1               auto-runs install or uninstall without clicking
//   MASTERSWORD_SETUP_NO_SHORTCUTS=1       skips Desktop/Start Menu shortcuts and registers under MasterSword-test

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define SDL_MAIN_HANDLED
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#undef small

#include <SDL3/SDL.h>
#include <zstd.h>

#include <algorithm>
#include <atomic>
#include <float.h>
#include <math.h>
#include <mutex>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <thread>
#include <vector>

#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_sdlrenderer3.h"

// Embedded UI assets stored as standard Win32 RCDATA resources (setup.rc).
#define ID_ICON_PNG   101
#define ID_EMBLEM_PNG 102
#define ID_ROBOTO_TTF 103

static bool load_rcdata(int id, const void **out_data, size_t *out_size) {
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!res) return false;
    DWORD sz = SizeofResource(nullptr, res);
    HGLOBAL hg = LoadResource(nullptr, res);
    if (!hg || !sz) return false;
    const void *p = LockResource(hg);
    if (!p) return false;
    *out_data = p;
    *out_size = (size_t)sz;
    return true;
}

static const char kName[] = "MasterSword";
static const char kBadge[] = "OCARINA OF TIME PC";
static const wchar_t kNameW[] = L"MasterSword (The Legend of Zelda: Ocarina of Time PC)";
static const wchar_t kBrandW[] = L"MasterSword";
static const wchar_t *uninst_key(void) {
    return getenv("MASTERSWORD_SETUP_NO_SHORTCUTS")
               ? L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\MasterSword-test"
               : L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\MasterSword";
}
static const char kMagic[8] = {'M', 'S', 'W', 'O', 'R', 'D', '0', '3'};

// ---- MasterSword Obsidian & Triforce Gold Palette (matches in-game MasterSword Obsidian theme)
#define C_BG          IM_COL32(11, 14, 22, 255)
#define C_PANEL       IM_COL32(18, 23, 36, 245)
#define C_RAISED      IM_COL32(28, 35, 54, 255)
#define C_HOVER       IM_COL32(38, 48, 74, 255)
#define C_PRESSED     IM_COL32(50, 62, 92, 255)
#define C_ACCENT      IM_COL32(240, 196, 75, 255)
#define C_ACCENT_HOT  IM_COL32(252, 218, 118, 255)
#define C_ACCENT_DOWN IM_COL32(204, 158, 46, 255)
#define C_ACCENT_INK  IM_COL32(14, 12, 8, 255)
#define C_SKY         IM_COL32(142, 197, 252, 255)
#define C_EMERALD     IM_COL32(82, 209, 140, 255)
#define C_RUBY        IM_COL32(224, 92, 92, 255)
#define C_AMETHYST    IM_COL32(167, 139, 250, 255)
#define C_TEXT        IM_COL32(240, 237, 230, 255)
#define C_HEADING     IM_COL32(198, 206, 222, 255)
#define C_DIM         IM_COL32(138, 148, 170, 255)
#define C_OFF         IM_COL32(86, 94, 114, 255)
#define C_LINE        IM_COL32(240, 196, 75, 82)
#define C_OK          IM_COL32(82, 209, 140, 255)
#define C_WARN        IM_COL32(245, 176, 66, 255)
#define C_BAD         IM_COL32(242, 112, 104, 255)

static ImVec4 v4(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

static std::wstring wide(const std::string &s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(n ? n - 1 : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
    return w;
}
static std::string utf8(const std::wstring &w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n ? n - 1 : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
    return s;
}
static std::wstring self_path(void) {
    wchar_t p[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(nullptr, p, (DWORD)(sizeof p / sizeof *p));
    return std::wstring(p, n);
}
static std::wstring dir_of(const std::wstring &p) {
    size_t k = p.find_last_of(L"\\/");
    return k == std::wstring::npos ? L"." : p.substr(0, k);
}
static void human(uint64_t b, char *out, size_t n) {
    if (b >= (1ull << 30)) snprintf(out, n, "%.1f GB", b / 1073741824.0);
    else snprintf(out, n, "%.0f MB", b / 1048576.0);
}

// ---- Embedded payload (MSWORD03)
struct Entry { std::string path; uint64_t size, csize, at; };
struct Payload {
    uint64_t offset = 0, total = 0;
    std::string version;
    std::vector<Entry> files;
    bool ok = false;
};

static Payload read_payload(const std::wstring &exe) {
    Payload pl;
    FILE *f = _wfopen(exe.c_str(), L"rb");
    if (!f) return pl;
    char foot[16];
    if (_fseeki64(f, -16, SEEK_END) || fread(foot, 1, 16, f) != 16 || memcmp(foot + 8, kMagic, 8)) return fclose(f), pl;
    memcpy(&pl.offset, foot, 8);
    char head[8];
    uint32_t count = 0, vlen = 0;
    if (_fseeki64(f, (long long)pl.offset, SEEK_SET) || fread(head, 1, 8, f) != 8 || memcmp(head, kMagic, 8) ||
        fread(&count, 4, 1, f) != 1 || fread(&pl.total, 8, 1, f) != 1 || fread(&vlen, 4, 1, f) != 1 || vlen > 256)
        return fclose(f), pl;
    pl.version.resize(vlen);
    if (vlen && fread(pl.version.data(), 1, vlen, f) != vlen) return fclose(f), pl;
    for (uint32_t i = 0; i < count; i++) {
        uint16_t n = 0;
        Entry e;
        if (fread(&n, 2, 1, f) != 1) return fclose(f), pl;
        e.path.resize(n);
        if (fread(e.path.data(), 1, n, f) != n || fread(&e.size, 8, 1, f) != 1 || fread(&e.csize, 8, 1, f) != 1)
            return fclose(f), pl;
        e.at = (uint64_t)_ftelli64(f);
        if (_fseeki64(f, (long long)e.csize, SEEK_CUR)) return fclose(f), pl;
        pl.files.push_back(std::move(e));
    }
    fclose(f);
    pl.ok = true;
    return pl;
}

struct Job {
    std::atomic<uint64_t> done{0}, total{0};
    std::atomic<int> state{0};   // 0 idle, 1 running, 2 finished, 3 failed
    std::mutex m;
    std::string current, error;
    void set_current(const std::string &s) { std::lock_guard<std::mutex> g(m); current = s; }
    std::string get_current(void) { std::lock_guard<std::mutex> g(m); return current; }
    void fail(const std::string &s) { { std::lock_guard<std::mutex> g(m); error = s; } state = 3; }
};
static Job g_job;

static bool make_dirs(const std::wstring &path) {
    int r = SHCreateDirectoryExW(nullptr, path.c_str(), nullptr);
    return r == ERROR_SUCCESS || r == ERROR_ALREADY_EXISTS || r == ERROR_FILE_EXISTS;
}

static void delete_tree(const std::wstring &path) {
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    std::wstring p = path + L'\0';
    SHFILEOPSTRUCTW op = {};
    op.wFunc = FO_DELETE;
    op.pFrom = p.c_str();
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    SHFileOperationW(&op);
}

static bool shortcut(const std::wstring &lnk, const std::wstring &target, const std::wstring &icon, const std::wstring &cwd) {
    IShellLinkW *sl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void **)&sl))) return false;
    sl->SetPath(target.c_str());
    sl->SetWorkingDirectory(cwd.c_str());
    sl->SetIconLocation(icon.c_str(), 0);
    sl->SetDescription(kNameW);
    IPersistFile *pf = nullptr;
    bool ok = false;
    if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, (void **)&pf))) {
        ok = SUCCEEDED(pf->Save(lnk.c_str(), TRUE));
        pf->Release();
    }
    sl->Release();
    return ok;
}

static std::wstring known(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    std::wstring s;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p))) s = p;
    CoTaskMemFree(p);
    return s;
}
static std::wstring desktop_lnk(void) { return known(FOLDERID_Desktop) + L"\\MasterSword (Ocarina of Time PC).lnk"; }
static std::wstring menu_lnk(void) { return known(FOLDERID_Programs) + L"\\MasterSword (Ocarina of Time PC).lnk"; }

static void reg_str(HKEY k, const wchar_t *name, const std::wstring &v) {
    RegSetValueExW(k, name, 0, REG_SZ, (const BYTE *)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
}
static void reg_dword(HKEY k, const wchar_t *name, DWORD v) { RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE *)&v, 4); }

static void install_run(Payload pl, std::wstring exe, std::wstring dir, bool desk, bool menu) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    for (auto &ch : dir) if (ch == L'/') ch = L'\\';
    while (dir.size() > 3 && dir.back() == L'\\') dir.pop_back();
    g_job.total = pl.total;
    if (!make_dirs(dir)) return g_job.fail("The folder could not be created: " + utf8(dir));
    FILE *in = _wfopen(exe.c_str(), L"rb");
    if (!in) return g_job.fail("This setup could not read itself.");
    ZSTD_DCtx *dc = ZSTD_createDCtx();
    std::vector<char> ibuf(ZSTD_DStreamInSize()), obuf(ZSTD_DStreamOutSize());
    std::wstring manifest;
    for (const Entry &e : pl.files) {
        std::wstring rel = wide(e.path), out = dir + L"\\" + rel;
        for (auto &ch : out) if (ch == L'/') ch = L'\\';
        g_job.set_current(e.path);
        make_dirs(dir_of(out));
        FILE *o = _wfopen(out.c_str(), L"wb");
        if (!o) {
            fclose(in), ZSTD_freeDCtx(dc);
            return g_job.fail("Could not write " + e.path + ". Is MasterSword still running?");
        }
        _fseeki64(in, (long long)e.at, SEEK_SET);
        ZSTD_DCtx_reset(dc, ZSTD_reset_session_only);
        uint64_t left = e.csize;
        while (left) {
            size_t want = (size_t)std::min<uint64_t>(left, ibuf.size()), got = fread(ibuf.data(), 1, want, in);
            if (!got) break;
            left -= got;
            ZSTD_inBuffer ib = {ibuf.data(), got, 0};
            while (ib.pos < ib.size) {
                ZSTD_outBuffer ob = {obuf.data(), obuf.size(), 0};
                size_t r = ZSTD_decompressStream(dc, &ob, &ib);
                if (ZSTD_isError(r)) {
                    fclose(o), fclose(in), ZSTD_freeDCtx(dc);
                    return g_job.fail("This setup archive is damaged (" + e.path + "): download it again.");
                }
                fwrite(obuf.data(), 1, ob.pos, o);
                g_job.done += ob.pos;
            }
        }
        if (fclose(o)) return g_job.fail("Could not finish writing " + e.path + " (disk full?).");
        manifest += rel + L"\n";
    }
    ZSTD_freeDCtx(dc);
    {
        std::vector<char> stub((size_t)pl.offset);
        _fseeki64(in, 0, SEEK_SET);
        size_t got = fread(stub.data(), 1, stub.size(), in);
        FILE *u = _wfopen((dir + L"\\uninstall.exe").c_str(), L"wb");
        if (u) fwrite(stub.data(), 1, got, u), fclose(u);
        manifest += L"uninstall.exe\n";
    }
    fclose(in);
    {
        FILE *m = _wfopen((dir + L"\\mastersword-install.txt").c_str(), L"wb");
        if (m) {
            std::string s = utf8(manifest);
            fwrite(s.data(), 1, s.size(), m), fclose(m);
        }
    }
    // Clear stale shader caches on upgrade (never touches user/save, config/settings.toml, MasterSword.exe, ngx/, or mods).
    {
        DeleteFileW((dir + L"\\cache\\mastersword_vk_pipelines.bin").c_str());
        DeleteFileW((dir + L"\\cache\\mastersword_programs.bin").c_str());
    }
    std::wstring launcher = dir + L"\\MasterSwordLauncher.exe";
    std::wstring icon = dir + L"\\mastersword.ico";
    if (GetFileAttributesW(icon.c_str()) == INVALID_FILE_ATTRIBUTES) icon = launcher;
    if (desk) shortcut(desktop_lnk(), launcher, icon, dir);
    if (menu) shortcut(menu_lnk(), launcher, icon, dir);
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, uninst_key(), 0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr) == ERROR_SUCCESS) {
        reg_str(k, L"DisplayName", kNameW);
        reg_str(k, L"DisplayVersion", wide(pl.version));
        reg_str(k, L"Publisher", kBrandW);
        reg_str(k, L"DisplayIcon", icon);
        reg_str(k, L"InstallLocation", dir);
        reg_str(k, L"UninstallString", L"\"" + dir + L"\\uninstall.exe\"");
        reg_str(k, L"URLInfoAbout", L"https://github.com/STS78721/OOT-MASTERSWORD");
        reg_dword(k, L"NoModify", 1);
        reg_dword(k, L"NoRepair", 1);
        reg_dword(k, L"EstimatedSize", (DWORD)(pl.total / 1024));
        RegCloseKey(k);
    }
    CoUninitialize();
    g_job.state = 2;
}

static std::mutex g_left_m;
static std::vector<std::wstring> g_left_files;
static void delete_retry(const std::wstring &p) {
    for (int i = 0; i < 30; i++) {
        if (DeleteFileW(p.c_str())) return;
        DWORD e = GetLastError();
        if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) return;
        Sleep(100);
    }
    std::lock_guard<std::mutex> g(g_left_m);
    g_left_files.push_back(p);
}

static void uninstall_run(std::wstring dir, bool everything) {
    g_job.total = 1;
    std::wstring self = L"uninstall.exe";
    if (everything) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                std::wstring n = fd.cFileName;
                if (n == L"." || n == L".." || !_wcsicmp(n.c_str(), self.c_str())) continue;
                g_job.set_current(utf8(n));
                delete_tree(dir + L"\\" + n);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    } else {
        FILE *m = _wfopen((dir + L"\\mastersword-install.txt").c_str(), L"rb");
        std::string text;
        if (m) {
            char buf[65536];
            size_t n;
            while ((n = fread(buf, 1, sizeof buf, m))) text.append(buf, n);
            fclose(m);
        }
        std::vector<std::wstring> dirs;
        size_t a = 0;
        while (a < text.size()) {
            size_t b = text.find('\n', a);
            if (b == std::string::npos) b = text.size();
            std::wstring rel = wide(text.substr(a, b - a));
            a = b + 1;
            if (rel.empty() || !_wcsicmp(rel.c_str(), self.c_str())) continue;
            g_job.set_current(utf8(rel));
            std::wstring p = dir + L"\\" + rel;
            for (auto &ch : p) if (ch == L'/') ch = L'\\';
            delete_retry(p);
            for (std::wstring d = dir_of(p); d.size() > dir.size(); d = dir_of(d)) dirs.push_back(d);
        }
        DeleteFileW((dir + L"\\mastersword-install.txt").c_str());
        std::sort(dirs.begin(), dirs.end(), [](const std::wstring &x, const std::wstring &y) { return x.size() > y.size(); });
        for (const auto &d : dirs) RemoveDirectoryW(d.c_str());
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (!getenv("MASTERSWORD_SETUP_NO_SHORTCUTS")) {
        DeleteFileW(desktop_lnk().c_str());
        DeleteFileW(menu_lnk().c_str());
    }
    CoUninitialize();
    RegDeleteKeyW(HKEY_CURRENT_USER, uninst_key());
    g_job.done = 1;
    g_job.state = 2;
}

static void delete_self_later(const std::wstring &dir) {
    {
        std::lock_guard<std::mutex> g(g_left_m);
        for (const auto &f : g_left_files) MoveFileExW(f.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
        for (const auto &f : g_left_files)
            for (std::wstring d = dir_of(f); d.size() > dir.size(); d = dir_of(d))
                MoveFileExW(d.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    }
    MoveFileExW((dir + L"\\uninstall.exe").c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    MoveFileExW(dir.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
}

// ---- Drawing: Temple of Time Obsidian & Triforce Gold Sanctum Backdrop + Pedestal Rune Rings + Floating MasterSword Crest
struct Ui {
    SDL_Window *win = nullptr;
    SDL_Renderer *ren = nullptr;
    SDL_Texture *icon = nullptr;
    SDL_Texture *emblem = nullptr;
    ImFont *body = nullptr, *head = nullptr, *big = nullptr, *small = nullptr;
    float scale = 1;
};
static Ui U;

static void draw_diamond(ImDrawList *dl, ImVec2 c, float r, ImU32 col) {
    ImVec2 pts[4] = {
        ImVec2(c.x, c.y - r),
        ImVec2(c.x + r * 0.65f, c.y),
        ImVec2(c.x, c.y + r),
        ImVec2(c.x - r * 0.65f, c.y),
    };
    dl->AddConvexPolyFilled(pts, 4, col);
}

static void draw_triforce_outline(ImDrawList *dl, ImVec2 center, float size, ImU32 col, float thick) {
    float h = size * 0.8660254f;
    ImVec2 top(center.x, center.y - h * 0.58f);
    ImVec2 bl(center.x - size * 0.5f, center.y + h * 0.42f);
    ImVec2 br(center.x + size * 0.5f, center.y + h * 0.42f);
    ImVec2 ml((top.x + bl.x) * 0.5f, (top.y + bl.y) * 0.5f);
    ImVec2 mr((top.x + br.x) * 0.5f, (top.y + br.y) * 0.5f);
    ImVec2 mb((bl.x + br.x) * 0.5f, (bl.y + br.y) * 0.5f);
    dl->AddTriangle(top, bl, br, col, thick);
    dl->AddTriangle(ml, mr, mb, col, thick * 0.85f);
}

static void draw_emblem(ImDrawList *dl, ImVec2 center, float r, float tilt) {
    if (U.emblem) {
        float s = r * 1.18f;
        float ca = cosf(tilt), sa = sinf(tilt);
        auto corner = [&](float dx, float dy) {
            return ImVec2(center.x + dx * ca - dy * sa, center.y + dx * sa + dy * ca);
        };
        dl->AddImageQuad((ImTextureID)(intptr_t)U.emblem, corner(-s, -s), corner(s, -s), corner(s, s), corner(-s, s));
        return;
    }
    dl->AddCircleFilled(center, r * 0.55f, C_ACCENT, 32);
}

static void backdrop(ImDrawList *dl, float w, float h, float t) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(w, h), C_BG);

    // Temple of Time obsidian-indigo atmospheric wash over right hero zone
    float x_start = w * 0.42f;
    dl->AddRectFilledMultiColor(ImVec2(x_start, 0), ImVec2(w, h),
                                IM_COL32(20, 27, 48, 255), IM_COL32(14, 19, 34, 255),
                                C_BG, C_BG);

    // Descending cathedral sunbeams from upper right stained-glass clerestory
    ImVec2 beam1[4] = {ImVec2(w * 0.68f, 0), ImVec2(w * 0.86f, 0), ImVec2(w * 0.72f, h), ImVec2(w * 0.48f, h)};
    dl->AddConvexPolyFilled(beam1, 4, IM_COL32(240, 196, 75, 11));
    ImVec2 beam2[4] = {ImVec2(w * 0.84f, 0), ImVec2(w * 0.98f, 0), ImVec2(w * 0.88f, h), ImVec2(w * 0.68f, h)};
    dl->AddConvexPolyFilled(beam2, 4, IM_COL32(142, 197, 252, 10));

    // Pedestal of Time sacred concentric rings + subtle Triforce geometry behind the MasterSword crest
    ImVec2 glow_c(w * 0.79f, h * 0.47f);
    dl->AddCircleFilled(glow_c, h * 0.30f, IM_COL32(240, 196, 75, 18), 48);
    dl->AddCircleFilled(glow_c, h * 0.19f, IM_COL32(142, 197, 252, 18), 48);
    dl->AddCircle(glow_c, h * 0.36f, IM_COL32(240, 196, 75, 48), 64, 1.5f * U.scale);
    dl->AddCircle(glow_c, h * 0.31f, IM_COL32(142, 197, 252, 34), 64, 1.0f * U.scale);
    draw_triforce_outline(dl, glow_c, h * 0.56f, IM_COL32(240, 196, 75, 28), 1.4f * U.scale);

    // Rotating sacred clockwork ticks around the Pedestal of Time ring
    for (int i = 0; i < 16; i++) {
        float ang = t * 0.08f + i * (6.2831853f / 16.0f);
        float r0 = h * 0.34f, r1 = h * 0.38f;
        dl->AddLine(ImVec2(glow_c.x + cosf(ang) * r0, glow_c.y + sinf(ang) * r0),
                    ImVec2(glow_c.x + cosf(ang) * r1, glow_c.y + sinf(ang) * r1),
                    (i % 4 == 0) ? IM_COL32(240, 196, 75, 105) : IM_COL32(142, 197, 252, 55), 1.4f * U.scale);
    }

    // Subtle stone altar base shadow below emblem
    dl->AddEllipseFilled(ImVec2(w * 0.79f, h * 0.74f), ImVec2(h * 0.22f, h * 0.032f),
                         IM_COL32(240, 196, 75, 26), 0.0f, 36);
    dl->AddEllipse(ImVec2(w * 0.79f, h * 0.74f), ImVec2(h * 0.22f, h * 0.032f),
                   IM_COL32(240, 196, 75, 60), 0.0f, 36, 1.1f * U.scale);

    // Drifting golden temple light motes & fairy sparkles
    static const struct { float fx, fy, r, spd, ph; int kind; } kMotes[] = {
        {0.66f, 0.14f, 6.5f, 1.3f, 0.4f, 0},
        {0.92f, 0.16f, 5.8f, 1.1f, 1.9f, 1},
        {0.64f, 0.70f, 5.4f, 1.5f, 3.0f, 2},
        {0.93f, 0.66f, 6.8f, 1.2f, 4.2f, 0},
        {0.78f, 0.09f, 5.0f, 1.8f, 2.5f, 0},
        {0.86f, 0.80f, 5.6f, 1.4f, 0.8f, 1},
        {0.61f, 0.39f, 4.6f, 1.3f, 5.0f, 1},
        {0.95f, 0.37f, 5.2f, 1.6f, 3.6f, 2},
    };
    for (const auto &s : kMotes) {
        float pulse = 0.55f + 0.45f * sinf(t * s.spd + s.ph);
        float dy = sinf(t * 0.6f + s.ph) * 5.0f * U.scale;
        int alpha = (int)(80 + 165 * pulse);
        ImU32 col = s.kind == 0 ? IM_COL32(240, 196, 75, alpha)
                  : s.kind == 1 ? IM_COL32(142, 197, 252, alpha)
                                : IM_COL32(82, 209, 140, alpha);
        draw_diamond(dl, ImVec2(w * s.fx, h * s.fy + dy), s.r * U.scale * (0.85f + 0.25f * pulse), col);
    }

    // Floating MasterSword Crest emblem
    float bob = sinf(t * 1.15f) * (h * 0.014f);
    ImVec2 emb_pos(w * 0.79f, h * 0.47f + bob);
    float emb_r = h * 0.195f;
    draw_emblem(dl, emb_pos, emb_r, sinf(t * 0.5f) * 0.018f);

    // Smooth obsidian fade behind left content column and footer
    ImU32 none = C_BG & ~IM_COL32_A_MASK;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(w * 0.47f, h), C_BG);
    dl->AddRectFilledMultiColor(ImVec2(w * 0.47f - 1, 0), ImVec2(w * 0.65f, h), C_BG, none, none, C_BG);
    dl->AddRectFilledMultiColor(ImVec2(0, h * 0.79f), ImVec2(w, h * 0.90f), none, none, C_BG, C_BG);
    dl->AddRectFilled(ImVec2(0, h * 0.90f - 1), ImVec2(w, h), C_BG);

    // Royal Hylian 5-color ribbon along the top edge (matches MasterSword Obsidian in-game menu)
    const ImU32 ribbon[5] = {C_ACCENT, C_EMERALD, C_RUBY, C_SKY, C_AMETHYST};
    float seg = w / 5.0f;
    for (int i = 0; i < 5; i++)
        dl->AddRectFilled(ImVec2(seg * i, 0), ImVec2(seg * (i + 1) + 1.0f, 3.5f * U.scale), ribbon[i]);
}

static bool accent_button(const char *label, ImVec2 size, bool enabled = true) {
    ImGui::PushStyleColor(ImGuiCol_Button, v4(enabled ? C_ACCENT : C_RAISED));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, v4(enabled ? C_ACCENT_HOT : C_RAISED));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, v4(enabled ? C_ACCENT_DOWN : C_RAISED));
    ImGui::PushStyleColor(ImGuiCol_Text, v4(enabled ? C_ACCENT_INK : C_OFF));
    bool r = ImGui::Button(label, size) && enabled;
    ImGui::PopStyleColor(4);
    return r;
}
static bool plain_button(const char *label, ImVec2 size) { return ImGui::Button(label, size); }

static void wrapped(ImU32 c, const char *s) {
    ImGui::PushStyleColor(ImGuiCol_Text, v4(c));
    ImGui::TextWrapped("%s", s);
    ImGui::PopStyleColor();
}

static void title_block(float S, const char *subtitle) {
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float mark = 80 * S;
    if (U.icon) dl->AddImage((ImTextureID)(intptr_t)U.icon, p, ImVec2(p.x + mark, p.y + mark));
    ImVec2 title_p(p.x + mark + 20 * S, p.y + 4 * S);
    ImGui::SetCursorScreenPos(title_p);
    ImGui::PushFont(U.big);
    ImGui::TextUnformatted(kName);
    ImVec2 tsz = ImGui::CalcTextSize(kName);
    ImGui::PopFont();

    // Triforce Gold pill badge right beside MasterSword
    float bfs = U.small->FontSize * 0.78f;
    ImVec2 bsz = U.small->CalcTextSizeA(bfs, FLT_MAX, 0, kBadge);
    float bw = bsz.x + 16 * S, bh = bsz.y + 8 * S;
    ImVec2 bp0(title_p.x + tsz.x + 14 * S, title_p.y + (tsz.y - bh) * 0.5f);
    ImVec2 bp1(bp0.x + bw, bp0.y + bh);
    dl->AddRectFilled(bp0, bp1, IM_COL32(36, 30, 18, 240), bh * 0.45f);
    dl->AddRect(bp0, bp1, C_ACCENT, bh * 0.45f, 0, 1.3f * S);
    dl->AddText(U.small, bfs, ImVec2(bp0.x + 8 * S, bp0.y + (bh - bsz.y) * 0.5f), C_ACCENT_HOT, kBadge);

    ImGui::SetCursorScreenPos(ImVec2(p.x + mark + 22 * S, title_p.y + tsz.y + 4 * S));
    ImGui::PushStyleColor(ImGuiCol_Text, v4(C_SKY));
    ImGui::TextUnformatted(subtitle);
    ImGui::PopStyleColor();
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + mark + 24 * S));
}

static void card(float S, float width, const char *title, const char *text) {
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float th = U.body->FontSize, dh = U.small->CalcTextSizeA(U.small->FontSize, FLT_MAX, width - 34 * S, text).y;
    float h = 12 * S + th + 6 * S + dh + 14 * S;
    dl->AddRectFilled(p, ImVec2(p.x + width, p.y + h), C_PANEL, 8 * S);
    dl->AddRect(p, ImVec2(p.x + width, p.y + h), C_LINE, 8 * S);
    dl->AddRectFilled(ImVec2(p.x, p.y + 12 * S), ImVec2(p.x + 4 * S, p.y + h - 12 * S), C_ACCENT, 2 * S);
    dl->AddText(U.body, th, ImVec2(p.x + 18 * S, p.y + 12 * S), C_TEXT, title);
    ImGui::SetCursorScreenPos(ImVec2(p.x + 18 * S, p.y + 12 * S + th + 6 * S));
    ImGui::PushFont(U.small);
    ImGui::PushStyleColor(ImGuiCol_Text, v4(C_HEADING));
    ImGui::PushTextWrapPos(p.x + width - 16 * S - ImGui::GetWindowPos().x);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    ImGui::TextUnformatted(text);
    ImGui::PopStyleVar();
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h + 12 * S));
}

static void progress(float S, float width, float f) {
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float h = 10 * S;
    dl->AddRectFilled(p, ImVec2(p.x + width, p.y + h), C_RAISED, h * 0.5f);
    if (f > 0) dl->AddRectFilled(p, ImVec2(p.x + width * fminf(f, 1.0f), p.y + h), C_ACCENT, h * 0.5f);
    ImGui::Dummy(ImVec2(width, h + 8 * S));
}

static std::mutex g_pick_m;
static std::string g_picked;
static void SDLCALL on_folder(void *, const char *const *list, int) {
    if (list && list[0]) {
        std::lock_guard<std::mutex> g(g_pick_m);
        g_picked = list[0];
    }
}

static uint64_t free_space(const std::wstring &dir) {
    std::wstring d = dir;
    ULARGE_INTEGER freeb;
    while (!d.empty()) {
        if (GetDiskFreeSpaceExW(d.c_str(), &freeb, nullptr, nullptr)) return freeb.QuadPart;
        std::wstring up = dir_of(d);
        if (up == d) break;
        d = up;
    }
    return 0;
}

enum Page { P_WELCOME, P_FOLDER, P_COPY, P_DONE, P_UNINSTALL, P_UNINSTALLING, P_UNINSTALLED };

static int setup_main(int argc, char **argv) {
    std::wstring exe = self_path(), exe_dir = dir_of(exe);
    std::wstring base = exe.substr(exe_dir.size() + 1);
    bool uninstall = !_wcsicmp(base.c_str(), L"uninstall.exe");
    for (int i = 1; i < argc; i++) uninstall |= !strcmp(argv[i], "--uninstall");
    Payload pl = uninstall ? Payload{} : read_payload(exe);

    int shot_frame = 0;
    std::string shot_page;
    if (const char *e = getenv("MASTERSWORD_SETUP_SHOT")) {
        shot_frame = atoi(e);
        if (const char *c = strchr(e, ':')) shot_page = c + 1;
    }

    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        MessageBoxW(nullptr, L"This setup could not open its window.", kNameW, MB_ICONERROR);
        return 1;
    }
    float ds = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (ds <= 0) ds = 1;
    U.win = SDL_CreateWindow(uninstall ? "MasterSword: Uninstall" : "MasterSword Setup",
                             (int)(1180 * ds), (int)(720 * ds), SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN);
    U.ren = U.win ? SDL_CreateRenderer(U.win, nullptr) : nullptr;
    if (!U.ren) {
        MessageBoxW(nullptr, L"This setup could not open its window.", kNameW, MB_ICONERROR);
        return 1;
    }
    SDL_SetRenderVSync(U.ren, 1);

    const void *icon_data = nullptr, *emblem_data = nullptr, *font_data = nullptr;
    size_t icon_size = 0, emblem_size = 0, font_size = 0;
    if (load_rcdata(ID_ICON_PNG, &icon_data, &icon_size)) {
        if (SDL_Surface *s = SDL_LoadPNG_IO(SDL_IOFromConstMem(icon_data, icon_size), true)) {
            SDL_SetWindowIcon(U.win, s);
            U.icon = SDL_CreateTextureFromSurface(U.ren, s);
            if (U.icon) SDL_SetTextureScaleMode(U.icon, SDL_SCALEMODE_LINEAR);
            SDL_DestroySurface(s);
        }
    }
    if (load_rcdata(ID_EMBLEM_PNG, &emblem_data, &emblem_size)) {
        if (SDL_Surface *bs = SDL_LoadPNG_IO(SDL_IOFromConstMem(emblem_data, emblem_size), true)) {
            U.emblem = SDL_CreateTextureFromSurface(U.ren, bs);
            if (U.emblem) SDL_SetTextureScaleMode(U.emblem, SDL_SCALEMODE_LINEAR);
            SDL_DestroySurface(bs);
        }
    }
    SDL_ShowWindow(U.win);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    float S = ds;
    U.scale = S;
    ImFontConfig fc;
    fc.FontDataOwnedByAtlas = false;
    static const ImWchar ranges[] = {0x0020, 0x017F, 0x2010, 0x2027, 0x2190, 0x2193, 0};
    if (load_rcdata(ID_ROBOTO_TTF, &font_data, &font_size)) {
        U.body = io.Fonts->AddFontFromMemoryTTF((void *)font_data, (int)font_size, 21 * S, &fc, ranges);
        U.small = io.Fonts->AddFontFromMemoryTTF((void *)font_data, (int)font_size, 17 * S, &fc, ranges);
        U.head = io.Fonts->AddFontFromMemoryTTF((void *)font_data, (int)font_size, 28 * S, &fc, ranges);
        U.big = io.Fonts->AddFontFromMemoryTTF((void *)font_data, (int)font_size, 36 * S, &fc, ranges);
    } else {
        U.body = U.small = U.head = U.big = io.Fonts->AddFontDefault();
    }
    ImGuiStyle &st = ImGui::GetStyle();
    ImGui::StyleColorsDark(&st);
    st.WindowRounding = 0; st.FrameRounding = 6; st.GrabRounding = 4; st.WindowBorderSize = 0;
    st.FramePadding = ImVec2(16, 9); st.ItemSpacing = ImVec2(12, 12); st.WindowPadding = ImVec2(0, 0);
    st.ScaleAllSizes(S);
    ImVec4 *c = st.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_Text] = v4(C_TEXT);
    c[ImGuiCol_TextDisabled] = v4(C_DIM);
    c[ImGuiCol_Button] = v4(C_RAISED);
    c[ImGuiCol_ButtonHovered] = v4(C_HOVER);
    c[ImGuiCol_ButtonActive] = v4(C_PRESSED);
    c[ImGuiCol_FrameBg] = v4(C_RAISED);
    c[ImGuiCol_FrameBgHovered] = v4(C_HOVER);
    c[ImGuiCol_FrameBgActive] = v4(C_PRESSED);
    c[ImGuiCol_CheckMark] = v4(C_ACCENT_HOT);
    c[ImGuiCol_NavCursor] = v4(C_SKY);
    c[ImGuiCol_TextSelectedBg] = ImVec4(0.94f, 0.77f, 0.29f, 0.35f);
    c[ImGuiCol_Border] = v4(C_LINE);
    ImGui_ImplSDL3_InitForSDLRenderer(U.win, U.ren);
    ImGui_ImplSDLRenderer3_Init(U.ren);

    Page page = uninstall ? P_UNINSTALL : P_WELCOME;
    if (shot_page == "folder") page = P_FOLDER;
    else if (shot_page == "copy") page = P_COPY, g_job.total = 320ULL * 1024 * 1024, g_job.done = 214ULL * 1024 * 1024, g_job.set_current("MasterSwordLauncher.exe");
    else if (shot_page == "done") page = P_DONE;
    else if (shot_page == "uninstall") page = P_UNINSTALL, uninstall = true;
    std::string sys_drive = "C:";
    if (const char *sd = getenv("SystemDrive")) sys_drive = sd;
    char path[1024];
    snprintf(path, sizeof path, "%s\\Games\\MasterSword", sys_drive.c_str());
    if (const char *d = getenv("MASTERSWORD_SETUP_DIR")) snprintf(path, sizeof path, "%s", d);
    bool desk = true, menu = true, launch = true, everything = false;
    bool auto_mode = getenv("MASTERSWORD_SETUP_AUTO") != nullptr;
    bool auto_run = auto_mode;
    if (getenv("MASTERSWORD_SETUP_NO_SHORTCUTS")) desk = menu = false;
    if (auto_run && !uninstall && !shot_frame) page = P_FOLDER;
    std::thread worker;
    float phase = 1.2f;
    bool quit = false;
    int frame = 0;
    const char *ver_str = pl.version.empty() ? "0.3.0" : pl.version.c_str();
    while (!quit) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_ImplSDL3_ProcessEvent(&ev);
            if (ev.type == SDL_EVENT_QUIT || ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                if (g_job.state != 1) quit = true;
            }
        }
        {
            std::lock_guard<std::mutex> g(g_pick_m);
            if (!g_picked.empty()) {
                std::string p = g_picked;
                if (p.find("MasterSword") == std::string::npos)
                    p += "\\MasterSword";
                snprintf(path, sizeof path, "%s", p.c_str());
                g_picked.clear();
            }
        }
        if (!shot_frame && !(SDL_GetWindowFlags(U.win) & SDL_WINDOW_INPUT_FOCUS)) SDL_Delay(30);
        else if (!shot_frame) phase += io.DeltaTime * 0.65f;
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        int pw, ph;
        SDL_GetRenderOutputSize(U.ren, &pw, &ph);
        float W = (float)pw, H = (float)ph;
        backdrop(ImGui::GetBackgroundDrawList(), W, H, phase);
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(W, H));
        ImGui::Begin("##setup", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground);
        ImGui::PushFont(U.body);
        float x0 = 64 * S, colw = fminf(W * 0.56f, 680 * S), top = 52 * S, foot = H - 84 * S;
        ImGui::Indent(x0);
        ImGui::SetCursorScreenPos(ImVec2(x0, top));
        ImVec2 bsz(170 * S, 0);
        auto footer = [&](void) { ImGui::SetCursorScreenPos(ImVec2(x0, foot)); };

        switch (page) {
        case P_WELCOME: {
            char sub[160];
            snprintf(sub, sizeof sub, "MasterSword v%s  \xc2\xb7  Pure-Rust Native PC Recompilation", ver_str);
            title_block(S, sub);
            card(S, colw, "100% Pure-Rust Engine, Native HLE & AVX2 Kernels",
                 "Recompiles OoT 1.1.3 & 1.1.1 natively with PtrHash dispatch, native Rust sync & audio DSP, AVX2 cloth & occlusion, and multi-threaded shader precompilation.");
            card(S, colw, "Vulkan 1.4 Fast-Path, Native 4K & 2x-6x FrameGen",
                 "Automatic Vulkan 1.4 host_image_copy direct VRAM uploads (clean 1.3 fallback), DLSS 4.5, FSR 4.1, XeSS 2.0, Reflex MFG pacing fix, and full HDR output.");
            card(S, colw, "MasterSword Launcher & Obsidian In-Game Menu",
                 "Includes MasterSwordLauncher to build MasterSword.exe directly from your own .nup or dump folder, configure upscalers/mods, and upgrade cleanly.");
            ImGui::SetCursorScreenPos(ImVec2(x0, ImGui::GetCursorScreenPos().y + 4 * S));
            ImGui::PushTextWrapPos(x0 + colw);
            ImGui::PushFont(U.small);
            wrapped(C_WARN, "No copyrighted game files, saves, or personal settings are included. After installing, "
                            "MasterSwordLauncher builds MasterSword.exe directly from your own OoT 1.1.3 or 1.1.1 dump.");
            ImGui::PopFont();
            ImGui::PopTextWrapPos();
            if (!pl.ok && !shot_frame) {
                ImGui::PushFont(U.small);
                wrapped(C_BAD, "No embedded payload was found in this setup executable.");
                ImGui::PopFont();
            }
            footer();
            if (accent_button("Next", bsz, pl.ok || shot_frame)) page = P_FOLDER;
            ImGui::SameLine();
            if (plain_button("Cancel", bsz)) quit = true;
            break;
        }
        case P_FOLDER: {
            title_block(S, "Where should MasterSword install?");
            ImGui::PushFont(U.small);
            wrapped(C_HEADING, "Install folder");
            ImGui::PopFont();
            ImGui::SetNextItemWidth(colw - 150 * S);
            ImGui::InputText("##dir", path, sizeof path);
            ImGui::SameLine();
            if (plain_button("Browse...", ImVec2(138 * S, 0)))
                SDL_ShowOpenFolderDialog(on_folder, nullptr, U.win, path, false);
            uint64_t freeb = free_space(wide(path));
            char need[32], have[32], line[192];
            human(pl.total, need, sizeof need);
            human(freeb, have, sizeof have);
            snprintf(line, sizeof line, "Launcher & Runtime: %s.  Building from your OoT 1.1.3/1.1.1 dump uses ~1.5 GB (reads .nup in place).  Free there: %s",
                     need, have);
            ImGui::PushTextWrapPos(x0 + colw);
            ImGui::PushFont(U.small);
            wrapped(freeb && freeb < pl.total + (3ull << 30) ? C_WARN : C_DIM, line);
            ImGui::PopFont();
            ImGui::PopTextWrapPos();
            ImGui::Dummy(ImVec2(1, 10 * S));
            ImGui::Checkbox("Desktop shortcut (MasterSword)", &desk);
            ImGui::Checkbox("Start menu shortcut", &menu);
            ImGui::Dummy(ImVec2(1, 10 * S));
            ImGui::PushTextWrapPos(x0 + colw);
            ImGui::PushFont(U.small);
            wrapped(C_DIM, "Installing over an existing folder upgrades cleanly while preserving your MasterSword.exe, "
                           "user/save slots, settings.toml, upscaler runtimes, and mods. No administrator rights required.");
            ImGui::PopFont();
            ImGui::PopTextWrapPos();
            footer();
            bool go = accent_button("Install", bsz, path[0] != 0) || (auto_run && pl.ok);
            if (go && !shot_frame) {
                auto_run = false;
                page = P_COPY;
                g_job.state = 1;
                worker = std::thread(install_run, pl, exe, wide(path), desk, menu);
            }
            ImGui::SameLine();
            if (plain_button("Back", bsz)) page = P_WELCOME;
            ImGui::SameLine();
            if (plain_button("Cancel", bsz)) quit = true;
            break;
        }
        case P_COPY: {
            title_block(S, g_job.state == 3 ? "Something went wrong" : "Installing MasterSword...");
            uint64_t d = g_job.done, t = g_job.total;
            float f = t ? (float)d / (float)t : 0;
            progress(S, colw, f);
            char line[256], a[32], b[32];
            human(d, a, sizeof a), human(t, b, sizeof b);
            snprintf(line, sizeof line, "%.0f %%   %s of %s", f * 100, a, b);
            ImGui::TextUnformatted(line);
            ImGui::PushFont(U.small);
            ImGui::PushTextWrapPos(x0 + colw);
            if (g_job.state == 3) {
                std::lock_guard<std::mutex> g(g_job.m);
                wrapped(C_BAD, g_job.error.c_str());
            } else {
                wrapped(C_DIM, g_job.get_current().c_str());
            }
            ImGui::PopTextWrapPos();
            ImGui::PopFont();
            if (g_job.state == 2) {
                if (worker.joinable()) worker.join();
                page = P_DONE;
            }
            footer();
            if (g_job.state == 3) {
                if (worker.joinable()) worker.join();
                if (plain_button("Back", bsz)) page = P_FOLDER, g_job.state = 0, g_job.done = 0;
                ImGui::SameLine();
                if (plain_button("Close", bsz)) quit = true;
            }
            break;
        }
        case P_DONE: {
            title_block(S, "Installed");
            ImGui::PushTextWrapPos(x0 + colw);
            wrapped(C_TEXT, "MasterSword (Pure-Rust Ocarina of Time PC) is installed.");
            ImGui::PushFont(U.small);
            wrapped(C_DIM, "Open MasterSwordLauncher, select your OoT 1.1.3 or 1.1.1 .nup file or dump folder, "
                           "and build MasterSword.exe in one click. Then launch and enjoy!");
            ImGui::PopFont();
            ImGui::PopTextWrapPos();
            ImGui::Dummy(ImVec2(1, 8 * S));
            ImGui::Checkbox("Launch MasterSwordLauncher now", &launch);
            footer();
            if (accent_button("Finish", bsz)) {
                if (launch && !shot_frame) {
                    std::wstring dir = wide(path);
                    ShellExecuteW(nullptr, L"open", (dir + L"\\MasterSwordLauncher.exe").c_str(), nullptr, dir.c_str(), SW_SHOWNORMAL);
                }
                quit = true;
            }
            break;
        }
        case P_UNINSTALL: {
            title_block(S, "Uninstall");
            ImGui::PushTextWrapPos(x0 + colw);
            wrapped(C_TEXT, "This removes MasterSword's program files, shortcuts, and Windows installed apps entry.");
            ImGui::PopTextWrapPos();
            ImGui::Dummy(ImVec2(1, 8 * S));
            ImGui::Checkbox("Also remove MasterSword.exe, saves, settings, shader caches, and mods", &everything);
            ImGui::PushFont(U.small);
            ImGui::PushTextWrapPos(x0 + colw);
            wrapped(everything ? C_WARN : C_DIM, everything ? "Everything in this folder goes, your saves too. This cannot be undone."
                                                            : "Your saves, settings.toml, mods, and built MasterSword.exe stay in this folder.");
            ImGui::PopTextWrapPos();
            ImGui::PopFont();
            footer();
            if ((accent_button("Uninstall", bsz) || auto_run) && !shot_frame) {
                auto_run = false;
                page = P_UNINSTALLING;
                g_job.state = 1;
                worker = std::thread(uninstall_run, exe_dir, everything);
            }
            ImGui::SameLine();
            if (plain_button("Cancel", bsz)) quit = true;
            break;
        }
        case P_UNINSTALLING:
        case P_UNINSTALLED: {
            bool done = g_job.state == 2;
            if (done && worker.joinable()) worker.join();
            title_block(S, done ? "Uninstalled" : "Removing...");
            ImGui::PushFont(U.small);
            wrapped(C_DIM, done ? "MasterSword was removed. May the Triforce guide your path!" : g_job.get_current().c_str());
            ImGui::PopFont();
            footer();
            if (done && (accent_button("Close", bsz) || auto_mode)) {
                delete_self_later(exe_dir);
                quit = true;
            }
            break;
        }
        }
        ImGui::Unindent(x0);
        {
            ImGui::PushFont(U.small);
            char v[96];
            snprintf(v, sizeof v, "MasterSword v%s", ver_str);
            ImVec2 vs = ImGui::CalcTextSize(v);
            ImGui::GetWindowDrawList()->AddText(ImVec2(W - vs.x - 40 * S, H - vs.y - 34 * S), C_DIM, v);
            ImGui::PopFont();
        }
        ImGui::PopFont();
        ImGui::End();
        ImGui::Render();
        SDL_SetRenderDrawColor(U.ren, 11, 14, 22, 255);
        SDL_RenderClear(U.ren);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), U.ren);
        if (shot_frame && ++frame >= shot_frame) {
            SDL_Surface *s = SDL_RenderReadPixels(U.ren, nullptr);
            const char *out = getenv("MASTERSWORD_SETUP_SHOT_OUT");
            if (s) SDL_SavePNG(s, out && *out ? out : "mastersword_setup.png"), SDL_DestroySurface(s);
            quit = true;
        }
        SDL_RenderPresent(U.ren);
        if (auto_mode && page == P_DONE) quit = true;
    }
    if (worker.joinable()) worker.join();
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    if (U.emblem) SDL_DestroyTexture(U.emblem);
    if (U.icon) SDL_DestroyTexture(U.icon);
    SDL_DestroyRenderer(U.ren);
    SDL_DestroyWindow(U.win);
    SDL_Quit();
    return g_job.state == 3 ? 1 : 0;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    int argc = 0;
    LPWSTR *wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::string> args;
    std::vector<char *> argv;
    for (int i = 0; i < argc; i++) args.push_back(utf8(wargv[i]));
    for (auto &a : args) argv.push_back(a.data());
    LocalFree(wargv);
    return setup_main(argc, argv.data());
}
