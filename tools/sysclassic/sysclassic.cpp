#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shobjidl.h>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hrCo)) {
        return static_cast<int>(hrCo);
    }

    IOpenControlPanel* pCpl = nullptr;
    HRESULT hr = CoCreateInstance(
        CLSID_OpenControlPanel,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&pCpl)
    );

    if (SUCCEEDED(hr) && pCpl) {
        hr = pCpl->Open(L"Microsoft.System", nullptr, nullptr);
        pCpl->Release();
    }

    CoUninitialize();
    return SUCCEEDED(hr) ? 0 : static_cast<int>(hr);
}
