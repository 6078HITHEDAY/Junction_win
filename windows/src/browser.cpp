#include "browser.h"
#include <shellapi.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <winhttp.h>
#include <algorithm>
#include <cwctype>

static constexpr auto preferences = L"Software\\re.sonny.Junction";
DWORD setting(const wchar_t* name, DWORD fallback) {
    DWORD value, size = sizeof value;
    if (RegGetValueW(HKEY_CURRENT_USER, preferences, name, RRF_RT_REG_DWORD,
                     nullptr, &value, &size) == ERROR_SUCCESS) return value;
    return fallback;
}
void saveSetting(const wchar_t* name, DWORD value) {
    RegSetKeyValueW(HKEY_CURRENT_USER, preferences, name, REG_DWORD, &value, sizeof value);
}

bool isDefault(const wchar_t* scheme) {
    IApplicationAssociationRegistration* registration = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ApplicationAssociationRegistration, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&registration)))) return false;
    LPWSTR id = nullptr;
    bool result = SUCCEEDED(registration->QueryCurrentDefault(scheme, AT_URLPROTOCOL,
        AL_EFFECTIVE, &id)) && id && !_wcsicmp(id, L"Junction.URL");
    CoTaskMemFree(id);
    registration->Release();
    return result;
}

wstring schemeOf(const wstring& url) {
    if (url.empty() || url.size() > 32766 || iswspace(url.front()) || iswspace(url.back()) ||
        url.find_first_of(L"\"\\") != wstring::npos ||
        std::any_of(url.begin(), url.end(), [](wchar_t c){ return iswcntrl(c); })) return {};
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof parts;
    parts.dwHostNameLength = 1;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts) || !parts.dwHostNameLength) return {};
    if (parts.nScheme == INTERNET_SCHEME_HTTPS) return L"https";
    if (parts.nScheme == INTERNET_SCHEME_HTTP) return L"http";
    return {};
}

std::vector<wstring> split(const wstring& command) {
    if (command.empty()) return {};
    if (command.find(L'"') == wstring::npos && command.ends_with(L".exe") &&
        PathFileExistsW(command.c_str())) return {command};
    int count = 0;
    auto args = CommandLineToArgvW(command.c_str(), &count);
    if (!args) return {};
    std::vector<wstring> result(args, args + count);
    LocalFree(args);
    return result;
}

// Quote according to CommandLineToArgvW, including a trailing run of backslashes.
static wstring quote(const wstring& value) {
    if (!value.empty() && value.find_first_of(L" \t\"") == wstring::npos) return value;
    wstring result = L"\"";
    size_t slashes = 0;
    for (auto ch : value) {
        if (ch == L'\\') { ++slashes; continue; }
        result.append(ch == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        result += ch;
        slashes = 0;
    }
    return result.append(slashes * 2, L'\\') + L'"';
}

wstring Browser::command(const wstring& link) const {
    wstring result = quote(exe);
    bool inserted = false;
    for (const auto& arg : arguments) {
        if (arg == L"%1" || arg == L"%L" || arg == L"%l" || arg == L"%*") {
            if (!inserted) result += L" " + quote(link);
            inserted = true;
        } else result += L" " + quote(arg);
    }
    if (!inserted) result += L" " + quote(link);
    return result;
}

bool Browser::launch(const wstring& link) const {
    if (schemeOf(link).empty()) return false;
    auto line = command(link);
    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, nullptr, &startup, &process)) return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

static wstring read(HKEY root, const wstring& key, const wchar_t* name = nullptr) {
    DWORD size = 0;
    if (RegGetValueW(root, key.c_str(), name, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ,
                     nullptr, nullptr, &size) || !size) return {};
    wstring value(size / sizeof(wchar_t), 0);
    if (RegGetValueW(root, key.c_str(), name, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ,
                     nullptr, value.data(), &size)) return {};
    value.resize(wcslen(value.c_str()));
    return value;
}

std::vector<Browser> browsers(const wstring& scheme) {
    std::vector<Browser> list;
    for (auto hive : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE}) {
        for (auto view : {KEY_WOW64_64KEY, KEY_WOW64_32KEY}) {
            HKEY clients;
            if (RegOpenKeyExW(hive, L"Software\\Clients\\StartMenuInternet", 0,
                              KEY_READ | view, &clients)) continue;
            wchar_t key[256];
            for (DWORD i = 0; RegEnumKeyW(clients, i, key, 256) == ERROR_SUCCESS; ++i) {
                wstring client(key);
                wstring open = L"\\shell\\open\\command";
                auto args = split(read(clients, client + open));
                auto id = read(clients, client + L"\\Capabilities\\URLAssociations", scheme.c_str());
                if (!_wcsicmp(id.c_str(), L"Junction.URL")) continue;
                if (!id.empty()) {
                    HKEY classes;
                    if (!RegOpenKeyExW(HKEY_CLASSES_ROOT, L"", 0, KEY_READ | view, &classes)) {
                        auto protocol = split(read(classes, id + open));
                        RegCloseKey(classes);
                        if (!protocol.empty() && (args.empty() || !_wcsicmp(args[0].c_str(), protocol[0].c_str())))
                            args = protocol;
                    }
                }
                if (args.empty()) continue;
                const auto& exe = args[0];
                auto file = PathFindFileNameW(exe.c_str());
                if (PathIsRelativeW(exe.c_str()) || _wcsicmp(PathFindExtensionW(file), L".exe") ||
                    !_wcsicmp(file, L"Junction.exe") || !_wcsicmp(file, L"iexplore.exe") ||
                    !PathFileExistsW(exe.c_str())) continue;
                if (std::any_of(list.begin(), list.end(), [&](const Browser& browser) {
                    return !_wcsicmp(browser.exe.c_str(), exe.c_str());
                })) continue;
                auto name = read(clients, client);
                if (name.empty() || name.front() == L'@') name = client;
                list.push_back({name, exe, {args.begin() + 1, args.end()}});
            }
            RegCloseKey(clients);
        }
    }
    std::sort(list.begin(), list.end(), [](const Browser& a, const Browser& b) {
        return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0;
    });
    return list;
}
