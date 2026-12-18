#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE

#include <windows.h>
#include <shobjidl.h>
#include <shlguid.h>
#include <shlobj.h>
#include <exdisp.h>
#include <shlwapi.h>
#include <knownfolders.h>
#include <stdio.h>

namespace {

void LogHr(const wchar_t* operation, HRESULT hr) {
    wchar_t message[256]{};
    swprintf_s(message, _countof(message), L"sysclassic: %s = 0x%08lX\n",
               operation, static_cast<unsigned long>(hr));
    OutputDebugStringW(message);
}

bool IsControlPanelFrame(IShellBrowser* browser) {
    if (!browser) return false;

    IShellView* view = nullptr;
    HRESULT hr = browser->QueryActiveShellView(&view);
    LogHr(L"GetActiveShellView", hr);
    if (FAILED(hr) || !view) return false;

    IFolderView* folderView = nullptr;
    hr = view->QueryInterface(IID_PPV_ARGS(&folderView));
    LogHr(L"QueryInterface(IFolderView)", hr);

    bool match = false;
    if (SUCCEEDED(hr) && folderView) {
        IPersistFolder2* persistFolder = nullptr;
        hr = folderView->GetFolder(IID_PPV_ARGS(&persistFolder));
        LogHr(L"IFolderView::GetFolder(IPersistFolder2)", hr);

        if (SUCCEEDED(hr) && persistFolder) {
            PIDLIST_ABSOLUTE currentPidl = nullptr;
            PIDLIST_ABSOLUTE controlPanelPidl = nullptr;

            hr = persistFolder->GetCurFolder(&currentPidl);
            LogHr(L"IPersistFolder2::GetCurFolder", hr);

            if (SUCCEEDED(hr)) {
                hr = SHGetKnownFolderIDList(
                    FOLDERID_ControlPanelFolder, 0, nullptr, &controlPanelPidl);
                LogHr(L"SHGetKnownFolderIDList(ControlPanel)", hr);

                if (SUCCEEDED(hr) && currentPidl && controlPanelPidl) {
                    match = ILIsEqual(currentPidl, controlPanelPidl) != FALSE;
                }
            }

            CoTaskMemFree(currentPidl);
            CoTaskMemFree(controlPanelPidl);
            persistFolder->Release();
        }

        folderView->Release();
    }

    view->Release();
    return match;
}

HRESULT BrowseExistingControlPanelFrame(PCUIDLIST_ABSOLUTE targetPidl) {
    IShellWindows* shellWindows = nullptr;
    HRESULT hr = CoCreateInstance(
        CLSID_ShellWindows, nullptr, CLSCTX_LOCAL_SERVER,
        IID_PPV_ARGS(&shellWindows));
    LogHr(L"CoCreateInstance(ShellWindows)", hr);
    if (FAILED(hr) || !shellWindows) return FAILED(hr) ? hr : E_POINTER;

    long count = 0;
    hr = shellWindows->get_Count(&count);
    LogHr(L"IShellWindows::get_Count", hr);
    if (FAILED(hr)) {
        shellWindows->Release();
        return hr;
    }

    hr = HRESULT_FROM_WIN32(ERROR_NOT_FOUND);

    for (long i = 0; i < count; ++i) {
        VARIANT index;
        VariantInit(&index);
        index.vt = VT_I4;
        index.lVal = i;

        IDispatch* dispatch = nullptr;
        HRESULT itemHr = shellWindows->Item(index, &dispatch);
        LogHr(L"IShellWindows::Item", itemHr);
        VariantClear(&index);
        if (FAILED(itemHr) || !dispatch) continue;

        IServiceProvider* serviceProvider = nullptr;
        itemHr = dispatch->QueryInterface(IID_PPV_ARGS(&serviceProvider));
        LogHr(L"QueryInterface(IServiceProvider)", itemHr);

        if (SUCCEEDED(itemHr) && serviceProvider) {
            IShellBrowser* browser = nullptr;
            itemHr = serviceProvider->QueryService(
                SID_STopLevelBrowser, IID_PPV_ARGS(&browser));
            LogHr(L"QueryService(STopLevelBrowser)", itemHr);

            if (SUCCEEDED(itemHr) && browser) {
                if (IsControlPanelFrame(browser)) {
                    HWND frameWindow = nullptr;
                    itemHr = browser->GetWindow(&frameWindow);
                    LogHr(L"IShellBrowser::GetWindow", itemHr);

                    if (SUCCEEDED(itemHr) && frameWindow) {
                        SetForegroundWindow(frameWindow);
                    }

                    hr = browser->BrowseObject(
                        targetPidl, SBSP_SAMEBROWSER | SBSP_DEFMODE);
                    LogHr(L"IShellBrowser::BrowseObject", hr);

                    browser->Release();
                    serviceProvider->Release();
                    dispatch->Release();
                    break;
                }

                browser->Release();
            }

            serviceProvider->Release();
        }

        dispatch->Release();
    }

    shellWindows->Release();
    LogHr(L"BrowseExistingControlPanelFrame result", hr);
    return hr;
}

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    const HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool uninitializeCom = SUCCEEDED(hrCo);

    // COM is already initialized in another apartment mode; calls remain valid.
    if (FAILED(hrCo) && hrCo != RPC_E_CHANGED_MODE) {
        LogHr(L"CoInitializeEx", hrCo);
        return static_cast<int>(hrCo);
    }
    LogHr(L"CoInitializeEx", hrCo);

    PIDLIST_ABSOLUTE systemPidl = nullptr;
    HRESULT hr = SHParseDisplayName(
        L"::{26EE0668-A00A-44D7-9371-BEB064C98683}\\::{BB06C0E4-D293-4f75-8A90-CB05B6477EEE}",
        nullptr, &systemPidl, 0, nullptr);
    LogHr(L"SHParseDisplayName(System)", hr);

    if (SUCCEEDED(hr) && systemPidl) {
        hr = BrowseExistingControlPanelFrame(systemPidl);
        CoTaskMemFree(systemPidl);
    } else if (SUCCEEDED(hr)) {
        hr = E_POINTER;
    }

    // Intentionally no IOpenControlPanel fallback: a separate window would
    // conceal failure of the in-frame navigation test.
    LogHr(L"Final result", hr);

    if (uninitializeCom) {
        CoUninitialize();
    }

    return SUCCEEDED(hr) ? 0 : static_cast<int>(hr);
}
