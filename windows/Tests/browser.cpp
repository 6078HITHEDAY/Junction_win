#include "../src/browser.h"
#include <cassert>
#include <cstdio>

int wmain(int argc, wchar_t** argv) {
    constexpr auto sample = L"https://example.org/路径?a=1&b=%2F#demo";
    if (argc > 1) {
        assert(argc == 4 && wstring(argv[1]) == L"--test" && wstring(argv[3]) == sample);
        HANDLE event = OpenEventW(EVENT_MODIFY_STATE,FALSE,argv[2]);
        assert(event && SetEvent(event));
        CloseHandle(event);
        return 0;
    }
    // Launch this test binary as a browser to check the real Windows argv round trip.
    wstring eventName = L"Local\\JunctionTest" + std::to_wstring(GetCurrentProcessId());
    HANDLE event = CreateEventW(nullptr,TRUE,FALSE,eventName.c_str());
    wchar_t path[32768];
    GetModuleFileNameW(nullptr,path,32768);
    Browser probe{L"Probe", path, {L"--test", eventName, L"%1"}};
    assert(event && probe.launch(sample) && WaitForSingleObject(event,5000)==WAIT_OBJECT_0);
    CloseHandle(event);
    for (auto invalid : {L"", L"example.org", L"http://", L"file:///C:/test", L"mailto:test",
                         L"https://a/\n", L"https://a/\"", L"https://a/\t"})
        assert(schemeOf(invalid).empty());
    Browser browser{L"Example", L"C:\\Example Browser.exe", {L"-osint", L"-url", L"%1", L"%L"}};
    for (wstring link : std::vector<wstring>{L"https://例子.测试/路径?a=%2F&b=1#片段", L"http://example.org/a b",
                                             L"HTTPS://example.com/" + wstring(8000, L'a')}) {
        assert(!schemeOf(link).empty());
        assert(split(browser.command(link)) == std::vector<wstring>({browser.exe,L"-osint",L"-url",link}));
        auto plain = browser;
        plain.arguments.clear();
        assert(split(plain.command(link)) == std::vector<wstring>({plain.exe, link}));
    }
    for (auto scheme : {L"http", L"https"}) {
        auto list = browsers(scheme);
        assert(!list.empty());
        for (auto& item : list) {
            wprintf(L"%ls: %ls\n", scheme, item.name.c_str());
            assert(_wcsicmp(item.name.c_str(), L"Junction"));
            for (auto& other : list) assert(&other == &item || _wcsicmp(item.exe.c_str(), other.exe.c_str()));
        }
    }
    puts("Browser checks passed");
    return 0;
}
