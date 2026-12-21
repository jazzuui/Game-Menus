# Manage Mods 3.4.0: the tests' (T) edits, run by splice.py after edits_330.py.
# The test's canvas and text become the shared ones (frag W: the start menu's
# page draws with them too); the real mods' pictures get the start menu's
# look as well, over Start Menu's sunset when one is given.

# --- the test's canvas, text and painter: frag W's --------------------------
start = T.index('''// A picture the page is painted into the way VISE's overlay draws it: text''')
end_mark = '''Painter test_painter(TestCanvas& canvas, TestText& text, bool backdrop)
{'''
end = T.index(end_mark, start)
end = T.index('\n}\n', end) + len('\n}\n')
T = T[:start] + '''// A picture the page is painted into, its own: RGBA. The pause menu behind
// it something not purple, to see it is hidden.
struct TestCanvas : PixelCanvas {
    std::vector<uint8_t> rgba;

    TestCanvas(int width, int height) : rgba(static_cast<std::size_t>(width) * height * 4u)
    {
        for (std::size_t i = 0; i < rgba.size(); i += 4) {
            rgba[i] = 20;
            rgba[i + 1] = 160;
            rgba[i + 2] = 60;
            rgba[i + 3] = 255;
        }
        px = rgba.data();
        w = width;
        h = height;
        stride = static_cast<std::ptrdiff_t>(width) * 4;
        ri = 0;
        bi = 2;
    }
};

// Text in Segoe UI sized as VISE's overlay (ImGui) sizes it.
using TestText = GdiText;

// The page drawn the way VISE's overlay draws it.
Painter test_painter(TestCanvas& canvas, TestText& text, bool backdrop)
{
    return cpu_painter(canvas, text, backdrop, false);
}
''' + T[end:]

# --- reading a picture (Start Menu's sunset) --------------------------------
T = edit(T, '''// A picture the page is painted into, its own: RGBA.''', '''// A picture file as RGBA (WIC). False: it couldn't be read.
bool load_picture(IWICImagingFactory* factory, const std::wstring& path, std::vector<uint8_t>& rgba, UINT& w, UINT& h)
{
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    if (!factory ||
        FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                  &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                     WICBitmapPaletteTypeCustom)) ||
        FAILED(converter->GetSize(&w, &h)) || w == 0 || h == 0)
        return false;
    rgba.assign(static_cast<std::size_t>(w) * h * 4u, 0);
    return SUCCEEDED(converter->CopyPixels(nullptr, w * 4, static_cast<UINT>(rgba.size()), rgba.data()));
}

// A picture the page is painted into, its own: RGBA.''')

T = edit(T, '''// The page drawn the way VISE's overlay draws it.
Painter test_painter(TestCanvas& canvas, TestText& text, bool backdrop)
{
    return cpu_painter(canvas, text, backdrop, false);
}
''', '''// The page drawn the way VISE's overlay draws it.
Painter test_painter(TestCanvas& canvas, TestText& text, bool backdrop)
{
    return cpu_painter(canvas, text, backdrop, false);
}

// What Start Menu draws behind the page (3.4.0): its sunset (`path`)
// stretched over w x h, RGBA; none: a dark plum.
std::vector<uint8_t> start_backdrop(IWICImagingFactory* factory, const std::wstring& path, int w, int h)
{
    std::vector<uint8_t> out(static_cast<std::size_t>(w) * h * 4u, 0);
    std::vector<uint8_t> src;
    UINT sw = 0, sh = 0;
    if (!path.empty() && load_picture(factory, path, src, sw, sh)) {
        PixelCanvas c(out.data(), w, h, static_cast<std::ptrdiff_t>(w) * 4, false);
        c.picture({0, 0, static_cast<double>(w), static_cast<double>(h)}, src, static_cast<int>(sw), static_cast<int>(sh));
    } else {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                uint8_t* p = &out[(static_cast<std::size_t>(y) * w + x) * 4u];
                const double t = static_cast<double>(y) / h;
                p[0] = static_cast<uint8_t>(34 + 40 * t);
                p[1] = static_cast<uint8_t>(13 + 10 * t);
                p[2] = static_cast<uint8_t>(30 + 12 * t);
            }
        }
    }
    for (std::size_t i = 3; i < out.size(); i += 4)
        out[i] = 255;
    return out;
}

// The start menu's page drawn by start_draw over `back` (as Start Menu hands
// it its picture: BGRA), saved as `file` (RGBA). False: not drawn or saved.
bool paint_start(IWICImagingFactory* factory, StartMenuPage& s, const std::vector<uint8_t>& back, int w, int h,
                 const std::wstring& file)
{
    std::vector<uint8_t> pixels = back;
    for (std::size_t i = 0; i + 3 < pixels.size(); i += 4)
        std::swap(pixels[i], pixels[i + 2]);
    const bool drawn = start_draw(s, pixels.data(), w, h, w * 4, 100.0);
    for (std::size_t i = 0; i + 3 < pixels.size(); i += 4)
        std::swap(pixels[i], pixels[i + 2]);
    return drawn && factory && save_png(factory, file, pixels, static_cast<UINT>(w), static_cast<UINT>(h));
}
''')

# --- the real mods in the start menu's look ---------------------------------
T = edit(T, '''void print_real(const std::wstring& runner, const std::wstring& pictures)
{''', '''void print_real(const std::wstring& runner, const std::wstring& pictures, const std::wstring& start_back)
{''')
T = edit(T, '''    picture(turned, L"real_leave");
}''', '''    picture(turned, L"real_leave");
    // 3.4.0: the same pages as the start menu shows them, over its sunset.
    const auto start_picture = [&](const Page& pg, int w, int h, const wchar_t* name) {
        StartMenuPage s;
        s.page = pg;
        s.page.start = true;
        s.keys = start_keys(env.controls);
        s.page.back_key = back_key_name(s.keys);
        s.env = env;
        const bool saved = paint_start(factory.Get(), s, start_backdrop(factory.Get(), start_back, w, h), w, h,
                                       pictures + L"\\\\" + name + L".png");
        std::printf("%s %s.png\\n", saved ? "painted" : "couldn't paint", utf8(name).c_str());
    };
    start_picture(page, 1920, 1080, L"start_real_list");
    start_picture(panel, 1920, 1080, L"start_real_info");
    start_picture(window, 1920, 1080, L"start_real_settings");
    start_picture(turned, 1920, 1080, L"start_real_leave");
    Page restart_lit = turned;
    restart_lit.button = kLeaveRestart;
    start_picture(restart_lit, 1920, 1080, L"start_real_leave_restart");
    start_picture(window, 2560, 1440, L"start_real_settings_1440p");
    Page pad_page = window;
    pad_page.pad = true;
    start_picture(pad_page, 1920, 1080, L"start_real_settings_pad");
}''')
T = edit(T, '''        print_real(argv[2], argc >= 4 ? argv[3] : L"");''',
         '''        print_real(argv[2], argc >= 4 ? argv[3] : L"", argc >= 5 ? argv[4] : L"");''')
T = edit(T, '''    const std::wstring asi = argc >= 3 ? argv[2] : L"";   // ManageMods.asi, for the helper's test under rundll32''',
         '''    const std::wstring asi = argc >= 3 ? argv[2] : L"";   // ManageMods.asi, for the helper's test under rundll32
    const std::wstring start_back = argc >= 4 ? argv[3] : L"";   // Start Menu's sunset, behind the start menu's pictures''')
