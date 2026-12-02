// Minimal Dear ImGui starter (Win32 + DirectX11), based on ImGui's example_win32_directx11
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <tchar.h>
#include <string>
#include <exception>
#include "rsa.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

// DirectX state
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int main() {
    // create the window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr),
                       nullptr, nullptr, nullptr, nullptr, L"RSAGuiClass", nullptr };
    ::RegisterClassExW(&wc);
    HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"RSA Tool", WS_OVERLAPPEDWINDOW,
        100, 100, 900, 600, nullptr, nullptr, wc.hInstance, nullptr);

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }
    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // set up ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    // UI state: declared outside the loop so it survives between frames
    char n_buf[32] = "";
    char e_buf[32] = "";
    char msg_buf[256] = "";
    std::string result;
    std::string error;

    // decrypt panel state
    char dn_buf[32] = "";
    char d_buf[32] = "";
    char cipher_buf[512] = "";
    std::string dec_result;
    std::string dec_error;

    // key generation panel state
    char p_buf[32] = "";
    char q_buf[32] = "";
    char ke_buf[32] = "";
    std::string key_result;
    std::string key_error;

    bool done = false;
    while (!done) {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        // handle window resize
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        // start a new frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // ---- your UI goes here ----
        ImGui::SetNextWindowSize(ImVec2(560, 620), ImGuiCond_FirstUseEver);
        ImGui::Begin("RSA Tool");

        ImGui::Text("Encrypt");
        ImGui::InputText("n", n_buf, sizeof(n_buf));
        ImGui::InputText("e", e_buf, sizeof(e_buf));
        ImGui::InputText("Message", msg_buf, sizeof(msg_buf));

        if (ImGui::Button("Encrypt")) { // true only on the frame it is clicked
            error.clear();
            result.clear();
            try {
                uint64 n = std::stoull(n_buf);
                uint64 e = std::stoull(e_buf);
                result = encrypt_text(msg_buf, n, e);
                if (result.empty()) error = "Message has no letters (digits and symbols are ignored)";
            }
            catch (const std::exception& ex) { // covers rsa.cpp throws and stoull failures
                error = ex.what();
            }
        }

        if (!result.empty())
            ImGui::TextWrapped("Ciphertext: %s", result.c_str());
        if (!error.empty())
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "Error: %s", error.c_str());

        // ---- Decrypt panel ----
        ImGui::Separator();
        ImGui::Text("Decrypt");
        ImGui::InputText("n##dec", dn_buf, sizeof(dn_buf));
        ImGui::InputText("d##dec", d_buf, sizeof(d_buf));
        ImGui::InputText("Ciphertext", cipher_buf, sizeof(cipher_buf));

        if (ImGui::Button("Decrypt")) {
            dec_error.clear();
            dec_result.clear();
            try {
                uint64 n = std::stoull(dn_buf);
                uint64 d = std::stoull(d_buf);
                dec_result = decrypt_text(cipher_buf, n, d);
                if (dec_result.empty()) dec_error = "Ciphertext is empty";
            }
            catch (const std::exception& ex) {
                dec_error = ex.what();
            }
        }

        if (!dec_result.empty())
            ImGui::TextWrapped("Plaintext: %s", dec_result.c_str());
        if (!dec_error.empty())
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "Error: %s", dec_error.c_str());

        // ---- Generate keys panel ----
        ImGui::Separator();
        ImGui::Text("Generate Keys");
        ImGui::InputText("p", p_buf, sizeof(p_buf));
        ImGui::InputText("q", q_buf, sizeof(q_buf));
        ImGui::InputText("e##key", ke_buf, sizeof(ke_buf));

        if (ImGui::Button("Generate Keys")) {
            key_error.clear();
            key_result.clear();
            try {
                uint64 p = std::stoull(p_buf);
                uint64 q = std::stoull(q_buf);
                uint64 e = std::stoull(ke_buf);
                uint64 n, d;
                generate_keys(p, q, e, n, d);
                key_result = "n = " + std::to_string(n) + ", d = " + std::to_string(d);
            }
            catch (const std::exception& ex) {
                key_error = ex.what();
            }
        }

        if (!key_result.empty())
            ImGui::TextWrapped("%s", key_result.c_str());
        if (!key_error.empty())
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "Error: %s", key_error.c_str());

        ImGui::End();
        // ---------------------------

        // render
        ImGui::Render();
        const float clear[4] = { 0.10f, 0.10f, 0.12f, 1.00f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_pSwapChain->Present(1, 0); // vsync on
    }

    // cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        levels, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) { // fall back to software driver
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
            levels, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    }
    if (res != S_OK) return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0; // disable ALT menu
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
