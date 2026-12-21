#include "renderer.h"
#include <shellapi.h>
#include <algorithm>

bool Renderer::init() {
    return SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.GetAddressOf())) &&
        SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(fonts.GetAddressOf()))) &&
        SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(images.GetAddressOf())));
}

bool Renderer::begin(HDC dc, RECT area, UINT dpi, unsigned background) {
    if (!canvas) {
        auto properties = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
        if (FAILED(factory->CreateDCRenderTarget(&properties, &canvas))) return false;
        if (FAILED(canvas->CreateSolidColorBrush(D2D1::ColorF(0u), &brush))) {
            canvas.Reset();
            return false;
        }
    }
    if (FAILED(canvas->BindDC(dc, &area))) return false;
    canvas->SetDpi(dpi, dpi);
    canvas->BeginDraw();
    canvas->Clear(D2D1::ColorF(background));
    return true;
}

void Renderer::end() {
    if (FAILED(canvas->EndDraw())) {
        icons.clear();
        brush.Reset();
        canvas.Reset();
    }
}

void Renderer::box(float x, float y, float width, float height, float radius, unsigned color, bool outline) {
    auto rect = D2D1::RoundedRect(D2D1::RectF(x, y, x + width, y + height), radius, radius);
    brush->SetColor(D2D1::ColorF(color));
    if (outline) canvas->DrawRoundedRectangle(rect, brush.Get(), 1.5f);
    else canvas->FillRoundedRectangle(rect, brush.Get());
}

void Renderer::label(const std::wstring& text, float y, float width, float height,
                     float size, unsigned color, bool bold, bool symbol) {
    ComPtr<IDWriteTextFormat> format;
    if (FAILED(fonts->CreateTextFormat(symbol ? L"Segoe MDL2 Assets" : L"Segoe UI", nullptr,
        bold ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"", &format))) return;
    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
    ComPtr<IDWriteInlineObject> dots;
    fonts->CreateEllipsisTrimmingSign(format.Get(), &dots);
    format->SetTrimming(&trim, dots.Get());
    brush->SetColor(D2D1::ColorF(color));
    canvas->DrawText(text.c_str(), text.size(), format.Get(), D2D1::RectF(2,y,width-2,y+height),
                     brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

void Renderer::icon(const std::wstring& path, float x, float y, float size) {
    auto& bitmap = icons[path];
    if (!bitmap) {
        HICON handle = nullptr;
        PrivateExtractIconsW(path.c_str(), 0, 256, 256, &handle, nullptr, 1, 0);
        if (!handle) ExtractIconExW(path.c_str(), 0, &handle, nullptr, 1);
        if (handle) {
            ComPtr<IWICBitmap> source;
            ComPtr<IWICBitmapSource> premultiplied;
            if (SUCCEEDED(images->CreateBitmapFromHICON(handle, &source)) &&
                SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, source.Get(), &premultiplied)))
                canvas->CreateBitmapFromWicBitmap(premultiplied.Get(), nullptr, &bitmap);
            DestroyIcon(handle);
        }
    }
    if (bitmap) canvas->DrawBitmap(bitmap.Get(), D2D1::RectF(x,y,x+size,y+size));
    else label(L"\uE774", y, x*2+size, size, size*.65f, 0x6596d4, false, true);
}
