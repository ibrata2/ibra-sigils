// IBRA SIGILS Lite — native Windows shell (C++ / Win32 + WebView2)
// برمجة وتطوير ابراهيم الخزرجي — https://ibraprogram.netlify.app/
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <wrl.h>
#include <string>
#include "WebView2.h"
#include "resource.h"

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

static ComPtr<ICoreWebView2Controller> g_ctrl;
static ComPtr<ICoreWebView2> g_web;
static HWND g_hwnd = nullptr;
static const UINT WM_APP_SAVEAS = WM_APP + 1;
static const wchar_t* kHost = L"ibra-sigils.app";
static const wchar_t* kStart = L"https://ibra-sigils.app/index.html";

static std::wstring ExeDir() {
    wchar_t p[MAX_PATH * 2] = {};
    GetModuleFileNameW(nullptr, p, MAX_PATH * 2);
    std::wstring s(p);
    return s.substr(0, s.find_last_of(L"\\/"));
}

static std::wstring DataDir() {
    PWSTR la = nullptr;
    std::wstring s;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &la)) && la) {
        s = la;
        CoTaskMemFree(la);
    } else {
        s = ExeDir();
    }
    s += L"\\IBRA SIGILS";
    CreateDirectoryW(s.c_str(), nullptr);
    return s;
}

static bool StartsWith(const std::wstring& s, const wchar_t* p) {
    return s.rfind(p, 0) == 0;
}

static void OpenExternal(const std::wstring& url) {
    if (StartsWith(url, L"https://") || StartsWith(url, L"http://"))
        ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

static void NoRuntime() {
    static bool shown = false;
    if (shown) return;
    shown = true;
    int r = MessageBoxW(g_hwnd,
        L"البرنامج يحتاج Microsoft Edge WebView2 Runtime حتى يشتغل.\n"
        L"تريد تفتح صفحة التحميل من مايكروسوفت؟\n\n"
        L"This app needs the Microsoft Edge WebView2 Runtime.\nOpen the download page?",
        L"IBRA SIGILS", MB_YESNO | MB_ICONINFORMATION);
    if (r == IDYES)
        ShellExecuteW(nullptr, L"open", L"https://go.microsoft.com/fwlink/p/?LinkId=2124703", nullptr, nullptr, SW_SHOWNORMAL);
    PostQuitMessage(0);
}

static void Resize() {
    if (!g_ctrl) return;
    RECT r;
    GetClientRect(g_hwnd, &r);
    g_ctrl->put_Bounds(r);
}

// Shows a Windows "Save As" dialog for every file the page offers (PNG, SVG, TTF, JSON).
static void DoSaveAs(ICoreWebView2DownloadStartingEventArgs* a, ICoreWebView2Deferral* d) {
    LPWSTR path = nullptr;
    a->get_ResultFilePath(&path);
    std::wstring def = path ? path : L"";
    if (path) CoTaskMemFree(path);
    size_t slash = def.find_last_of(L"\\/");
    std::wstring name = slash == std::wstring::npos ? def : def.substr(slash + 1);
    std::wstring dir = slash == std::wstring::npos ? L"" : def.substr(0, slash);

    bool handled = false;
    ComPtr<IFileSaveDialog> dlg;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) {
        dlg->SetFileName(name.c_str());
        std::wstring ext, pat, lbl;
        size_t dot = name.find_last_of(L'.');
        COMDLG_FILTERSPEC fs[2] = {{L"All files", L"*.*"}, {L"All files", L"*.*"}};
        UINT nfs = 1;
        if (dot != std::wstring::npos) {
            ext = name.substr(dot + 1);
            pat = L"*." + ext;
            lbl = ext + L" file";
            fs[0].pszName = lbl.c_str();
            fs[0].pszSpec = pat.c_str();
            nfs = 2;
            dlg->SetDefaultExtension(ext.c_str());
        }
        dlg->SetFileTypes(nfs, fs);
        if (!dir.empty()) {
            ComPtr<IShellItem> folder;
            if (SUCCEEDED(SHCreateItemFromParsingName(dir.c_str(), nullptr, IID_PPV_ARGS(&folder))))
                dlg->SetFolder(folder.Get());
        }
        HRESULT hr = dlg->Show(g_hwnd);
        if (SUCCEEDED(hr)) {
            ComPtr<IShellItem> item;
            if (SUCCEEDED(dlg->GetResult(&item))) {
                PWSTR p = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) {
                    DeleteFileW(p);  // the dialog already asked about replacing it
                    a->put_ResultFilePath(p);
                    a->put_Handled(TRUE);
                    CoTaskMemFree(p);
                    handled = true;
                }
            }
        } else if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
            a->put_Cancel(TRUE);
            handled = true;
        }
    }
    if (!handled) a->put_Handled(FALSE);
    d->Complete();
    d->Release();
    a->Release();
}

static void InitWebView() {
    std::wstring userData = DataDir() + L"\\WebView2";
    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(nullptr, userData.c_str(), nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [](HRESULT res, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(res) || !env) { NoRuntime(); return S_OK; }
                env->CreateCoreWebView2Controller(g_hwnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [](HRESULT r2, ICoreWebView2Controller* c) -> HRESULT {
                            if (FAILED(r2) || !c) { NoRuntime(); return S_OK; }
                            g_ctrl = c;
                            g_ctrl->get_CoreWebView2(&g_web);

                            ComPtr<ICoreWebView2Controller2> c2;
                            if (SUCCEEDED(g_ctrl.As(&c2))) {
                                COREWEBVIEW2_COLOR bg = {255, 0xEC, 0xEF, 0xEE};
                                c2->put_DefaultBackgroundColor(bg);
                            }

                            ComPtr<ICoreWebView2Settings> st;
                            g_web->get_Settings(&st);
                            st->put_IsStatusBarEnabled(FALSE);
#ifndef NDEBUG
                            st->put_AreDevToolsEnabled(TRUE);
#else
                            st->put_AreDevToolsEnabled(FALSE);
#endif
                            st->put_IsZoomControlEnabled(TRUE);

                            ComPtr<ICoreWebView2_3> w3;
                            if (SUCCEEDED(g_web.As(&w3))) {
                                std::wstring appDir = ExeDir() + L"\\app";
                                w3->SetVirtualHostNameToFolderMapping(kHost, appDir.c_str(),
                                    COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
                            }

                            // Links that open a new window (about page links) go to the default browser.
                            g_web->add_NewWindowRequested(
                                Callback<ICoreWebView2NewWindowRequestedEventHandler>(
                                    [](ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs* a) -> HRESULT {
                                        LPWSTR uri = nullptr;
                                        a->get_Uri(&uri);
                                        if (uri) { OpenExternal(uri); CoTaskMemFree(uri); }
                                        a->put_Handled(TRUE);
                                        return S_OK;
                                    }).Get(), nullptr);

                            // Keep the app window on the app itself.
                            g_web->add_NavigationStarting(
                                Callback<ICoreWebView2NavigationStartingEventHandler>(
                                    [](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* a) -> HRESULT {
                                        LPWSTR uri = nullptr;
                                        a->get_Uri(&uri);
                                        if (!uri) return S_OK;
                                        std::wstring u(uri);
                                        CoTaskMemFree(uri);
                                        if (StartsWith(u, L"https://ibra-sigils.app/") || StartsWith(u, L"about:") ||
                                            StartsWith(u, L"data:") || StartsWith(u, L"blob:"))
                                            return S_OK;
                                        a->put_Cancel(TRUE);
                                        OpenExternal(u);
                                        return S_OK;
                                    }).Get(), nullptr);

                            ComPtr<ICoreWebView2_4> w4;
                            if (SUCCEEDED(g_web.As(&w4))) {
                                w4->add_DownloadStarting(
                                    Callback<ICoreWebView2DownloadStartingEventHandler>(
                                        [](ICoreWebView2*, ICoreWebView2DownloadStartingEventArgs* a) -> HRESULT {
                                            ICoreWebView2Deferral* def = nullptr;
                                            if (FAILED(a->GetDeferral(&def)) || !def) return S_OK;
                                            a->AddRef();
                                            PostMessageW(g_hwnd, WM_APP_SAVEAS, (WPARAM)a, (LPARAM)def);
                                            return S_OK;
                                        }).Get(), nullptr);
                            }

                            Resize();
                            g_web->Navigate(kStart);
                            return S_OK;
                        }).Get());
                return S_OK;
            }).Get());
    if (FAILED(hr)) NoRuntime();
}

static void ApplyDarkTitleIfNeeded(HWND h) {
    DWORD v = 1, sz = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &sz) == ERROR_SUCCESS && v == 0) {
        BOOL dark = TRUE;
        DwmSetWindowAttribute(h, 20 /*DWMWA_USE_IMMERSIVE_DARK_MODE*/, &dark, sizeof(dark));
    }
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_SIZE:
        Resize();
        return 0;
    case WM_GETMINMAXINFO: {
        auto* mm = reinterpret_cast<MINMAXINFO*>(l);
        mm->ptMinTrackSize.x = 420;
        mm->ptMinTrackSize.y = 500;
        return 0;
    }
    case WM_DPICHANGED: {
        auto* r = reinterpret_cast<RECT*>(l);
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_APP_SAVEAS:
        DoSaveAs(reinterpret_cast<ICoreWebView2DownloadStartingEventArgs*>(w),
                 reinterpret_cast<ICoreWebView2Deferral*>(l));
        return 0;
    case WM_SETTINGCHANGE:
        ApplyDarkTitleIfNeeded(h);
        break;
    case WM_DESTROY:
        if (g_ctrl) g_ctrl->Close();
        g_ctrl.Reset();
        g_web.Reset();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APP));
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(0xEC, 0xEF, 0xEE));
    wc.lpszClassName = L"IbraSigilsLite";
    RegisterClassExW(&wc);

    int sw = GetSystemMetrics(SM_CXSCREEN), shh = GetSystemMetrics(SM_CYSCREEN);
    int ww = sw > 1400 ? 1320 : sw * 9 / 10, wh = shh > 1000 ? 900 : shh * 9 / 10;
    g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"رموز الأسماء · IBRA SIGILS Lite", WS_OVERLAPPEDWINDOW,
                             (sw - ww) / 2, (shh - wh) / 2, ww, wh, nullptr, nullptr, inst, nullptr);
    if (!g_hwnd) return 1;
    ApplyDarkTitleIfNeeded(g_hwnd);
    ShowWindow(g_hwnd, show == SW_SHOWDEFAULT ? SW_SHOWNORMAL : show);
    UpdateWindow(g_hwnd);

    InitWebView();

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    return (int)msg.wParam;
}
