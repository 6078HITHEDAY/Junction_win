#pragma once
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <map>
#include <tuple>
#include <string>

using Microsoft::WRL::ComPtr;
class Renderer {
  ComPtr<ID2D1Factory> factory;
  ComPtr<IDWriteFactory> fonts;
  ComPtr<IWICImagingFactory> images;
  ComPtr<ID2D1DCRenderTarget> canvas;
  ComPtr<ID2D1SolidColorBrush> brush;
  std::map<std::tuple<float,bool,bool>, ComPtr<IDWriteTextFormat>> formats;
  std::map<std::wstring, ComPtr<ID2D1Bitmap>> icons;
public:
  bool init();
  bool begin(HDC dc, RECT area, UINT dpi, unsigned background);
  void end();
  void box(float x, float y, float width, float height, float radius, unsigned color, bool outline = false);
  void label(const std::wstring& text, float x, float y, float width, float height,
       float size, unsigned color, bool bold = false, bool symbol = false);
  void icon(const std::wstring& path, float x, float y, float size);
};
