#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shobjidl.h>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    const HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool uninitializeCom = SUCCEEDED(hrCo);

    // RPC_E_CHANGED_MODE means COM is already initialized on this thread
    // with a different apartment model. COM calls are still permitted.
    if (FAILED(hrCo) && hrCo != RPC_E_CHANGED_MODE) {
        return static_cast<int>(hrCo);
    }

    IOpenControlPanel* controlPanel = nullptr;
    HRESULT hr = CoCreateInstance(
        CLSID_OpenControlPanel,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&controlPanel)
    );

    if (SUCCEEDED(hr)) {
        if (controlPanel) {
            hr = controlPanel->Open(L"Microsoft.System", nullptr, nullptr);
        } else {
            hr = E_POINTER;
        }
    }

    if (controlPanel) {
        controlPanel->Release();
    }

    if (uninitializeCom) {
        CoUninitialize();
    }

    return SUCCEEDED(hr) ? 0 : static_cast<int>(hr);
}
