#include "graphics_device.hpp"

#include <iterator>

#include "../resource_ids.hpp"

namespace jarvis {

GraphicsDevice::~GraphicsDevice() {
    Shutdown();
}

bool GraphicsDevice::Initialize(HINSTANCE instance) {
    return InitGraphics3D() && InitDirect2D() && InitComposition() && InitText(instance);
}

void GraphicsDevice::Shutdown() {
    fontCollection_.Reset();
    dwriteFactory_.Reset();
    fontFamily_.clear();
    if (!tempFontPath_.empty()) {
        DeleteFileW(tempFontPath_.c_str());
        tempFontPath_.clear();
    }
    compDevice_.Reset();
    d2dDevice_.Reset();
    d2dFactory_.Reset();
    dxgiDevice_.Reset();
    d3dDevice_.Reset();
}

bool GraphicsDevice::InitGraphics3D() {
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0};
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> immediate;
    HRESULT result = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels,
        static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION,
        d3dDevice_.ReleaseAndGetAddressOf(), nullptr, immediate.ReleaseAndGetAddressOf());
    if (FAILED(result)) {
        // WARP fallback keeps the widget usable on machines without a
        // usable GPU driver.
        result = D3D11CreateDevice(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels,
            static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION,
            d3dDevice_.ReleaseAndGetAddressOf(), nullptr, immediate.ReleaseAndGetAddressOf());
    }
    return SUCCEEDED(result) && SUCCEEDED(d3dDevice_.As(&dxgiDevice_));
}

bool GraphicsDevice::InitDirect2D() {
    D2D1_FACTORY_OPTIONS const factoryOptions{};
    HRESULT const result = D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &factoryOptions,
        reinterpret_cast<void**>(d2dFactory_.ReleaseAndGetAddressOf()));
    return SUCCEEDED(result) && SUCCEEDED(d2dFactory_->CreateDevice(
                                    dxgiDevice_.Get(), d2dDevice_.ReleaseAndGetAddressOf()));
}

bool GraphicsDevice::InitComposition() {
    return SUCCEEDED(DCompositionCreateDevice(
        dxgiDevice_.Get(), __uuidof(IDCompositionDevice),
        reinterpret_cast<void**>(compDevice_.ReleaseAndGetAddressOf())));
}

bool GraphicsDevice::InitText(HINSTANCE instance) {
    HRESULT const result =
        DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory5),
                            reinterpret_cast<IUnknown**>(dwriteFactory_.ReleaseAndGetAddressOf()));
    if (FAILED(result)) {
        return false;
    }

    // DirectWrite only reads fonts from files, so the embedded TTF is unpacked
    // to a temp file once per process and removed on shutdown.
    HRSRC resource = FindResourceW(instance, MAKEINTRESOURCEW(IDR_VAZIRMATN), RT_RCDATA);
    if (resource == nullptr) {
        return true;  // font is optional; Segoe UI fallback still works
    }
    HGLOBAL loaded = LoadResource(instance, resource);
    const void* data = loaded ? LockResource(loaded) : nullptr;
    const DWORD size = SizeofResource(instance, resource);
    if (data == nullptr || size == 0) {
        return true;
    }

    wchar_t tempDir[MAX_PATH]{};
    const DWORD dirLen = GetTempPathW(MAX_PATH, tempDir);
    if (dirLen == 0 || dirLen >= MAX_PATH) {
        return true;
    }
    wchar_t tempFile[MAX_PATH]{};
    if (GetTempFileNameW(tempDir, L"jvg", 0, tempFile) == 0) {
        return true;
    }
    HANDLE file = CreateFileW(tempFile, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        DeleteFileW(tempFile);
        return true;
    }
    DWORD written = 0;
    const BOOL writeOk = WriteFile(file, data, size, &written, nullptr);
    CloseHandle(file);
    if (writeOk == 0 || written != size) {
        DeleteFileW(tempFile);
        return true;
    }
    tempFontPath_ = tempFile;

    Microsoft::WRL::ComPtr<IDWriteFontFile> fontFile;
    if (FAILED(dwriteFactory_->CreateFontFileReference(tempFontPath_.c_str(), nullptr,
                                                       fontFile.ReleaseAndGetAddressOf()))) {
        return true;
    }
    Microsoft::WRL::ComPtr<IDWriteFontSetBuilder> setBuilderBase;
    if (FAILED(dwriteFactory_->CreateFontSetBuilder(setBuilderBase.ReleaseAndGetAddressOf()))) {
        return true;
    }
    Microsoft::WRL::ComPtr<IDWriteFontSetBuilder1> setBuilder;
    if (FAILED(setBuilderBase.As(&setBuilder))) {
        return true;
    }
    if (FAILED(setBuilder->AddFontFile(fontFile.Get()))) {
        Microsoft::WRL::ComPtr<IDWriteFontFaceReference> faceRef;
        if (FAILED(dwriteFactory_->CreateFontFaceReference(
                fontFile.Get(), 0, DWRITE_FONT_SIMULATIONS_NONE,
                faceRef.ReleaseAndGetAddressOf())) ||
            FAILED(setBuilder->AddFontFaceReference(faceRef.Get()))) {
            return true;
        }
    }
    Microsoft::WRL::ComPtr<IDWriteFontSet> fontSet;
    if (FAILED(setBuilder->CreateFontSet(fontSet.ReleaseAndGetAddressOf()))) {
        return true;
    }
    if (FAILED(dwriteFactory_->CreateFontCollectionFromFontSet(
            fontSet.Get(), fontCollection_.ReleaseAndGetAddressOf()))) {
        return true;
    }

    // Read the real family name from the font file instead of assuming it.
    Microsoft::WRL::ComPtr<IDWriteFontFamily> family;
    Microsoft::WRL::ComPtr<IDWriteLocalizedStrings> familyNames;
    if (fontCollection_ != nullptr &&
        SUCCEEDED(fontCollection_->GetFontFamily(0, family.ReleaseAndGetAddressOf())) &&
        family != nullptr &&
        SUCCEEDED(family->GetFamilyNames(familyNames.ReleaseAndGetAddressOf())) &&
        familyNames != nullptr) {
        wchar_t name[128]{};
        if (SUCCEEDED(familyNames->GetString(0, name, static_cast<UINT32>(std::size(name))))) {
            fontFamily_ = name;
        }
    }
    return true;
}

Microsoft::WRL::ComPtr<IDWriteTextFormat> GraphicsDevice::CreateTextFormat(
    float size, DWRITE_TEXT_ALIGNMENT alignment, DWRITE_READING_DIRECTION direction,
    DWRITE_WORD_WRAPPING wrapping, DWRITE_PARAGRAPH_ALIGNMENT paragraph) {
    Microsoft::WRL::ComPtr<IDWriteTextFormat> format;
    if (dwriteFactory_ == nullptr) {
        return format;
    }
    HRESULT result = E_FAIL;
    if (fontCollection_ != nullptr) {
        const wchar_t* family = fontFamily_.empty() ? L"Vazirmatn" : fontFamily_.c_str();
        result = dwriteFactory_->CreateTextFormat(
            family, fontCollection_.Get(), DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, size, L"fa-IR", format.ReleaseAndGetAddressOf());
    }
    if (FAILED(result) || format == nullptr) {
        dwriteFactory_->CreateTextFormat(
            L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, size, L"fa-IR", format.ReleaseAndGetAddressOf());
    }
    if (format == nullptr) {
        return format;
    }
    format->SetTextAlignment(alignment);
    format->SetParagraphAlignment(paragraph);
    format->SetReadingDirection(direction);
    format->SetWordWrapping(wrapping);
    return format;
}

}  // namespace jarvis
