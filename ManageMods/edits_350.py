# Manage Mods 3.5.0: the tests' (T) edits, run by splice.py after edits_340.py.
# The real mods' pictures in the start menu's look get Start Menu's own
# picture behind them, made as Start Menu makes it, when its background.jpg
# is given: the dark boxes, with and without the key hints.

# --- Start Menu's picture, as Start Menu makes it --------------------------
T = edit(T, '''    return drawn && factory && save_png(factory, file, pixels, static_cast<UINT>(w), static_cast<UINT>(h));
}
''', '''    return drawn && factory && save_png(factory, file, pixels, static_cast<UINT>(w), static_cast<UINT>(h));
}

// Start Menu's picture behind the page (3.5.0's previews), as its art_size()
// and darken() make it (Start Menu 1.2.0 to 1.4.0): `path`, its
// background.jpg, scaled by WIC's high quality cubic to cover w x h and cut
// evenly; then half its light kept, less toward the left edge and a little
// less at the top and bottom, green and blue a little less than red; the
// medium vignette; a 4x4 ordered dither. RGBA; empty: not read.
std::vector<uint8_t> menu_picture(IWICImagingFactory* factory, const std::wstring& path, int w, int h)
{
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    ComPtr<IWICBitmap> picture;
    ComPtr<IWICBitmapScaler> scaler;
    if (!factory || w <= 0 || h <= 0 ||
        FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                  &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                     WICBitmapPaletteTypeCustom)) ||
        FAILED(factory->CreateBitmapFromSource(converter.Get(), WICBitmapCacheOnLoad, &picture)))
        return {};
    UINT iw = 0, ih = 0;
    picture->GetSize(&iw, &ih);
    if (iw == 0 || ih == 0 || FAILED(factory->CreateBitmapScaler(&scaler)))
        return {};
    const double scale = std::max(static_cast<double>(w) / iw, static_cast<double>(h) / ih);
    const UINT sw = std::max<UINT>(static_cast<UINT>(w), static_cast<UINT>(std::ceil(iw * scale)));
    const UINT sh = std::max<UINT>(static_cast<UINT>(h), static_cast<UINT>(std::ceil(ih * scale)));
    HRESULT hr = scaler->Initialize(picture.Get(), sw, sh, WICBitmapInterpolationModeHighQualityCubic);
    if (FAILED(hr))
        hr = scaler->Initialize(picture.Get(), sw, sh, WICBitmapInterpolationModeFant);
    std::vector<uint8_t> px(static_cast<std::size_t>(w) * h * 4u);
    const WICRect cut{static_cast<INT>((sw - static_cast<UINT>(w)) / 2), static_cast<INT>((sh - static_cast<UINT>(h)) / 2), w, h};
    if (FAILED(hr) || FAILED(scaler->CopyPixels(&cut, static_cast<UINT>(w) * 4, static_cast<UINT>(px.size()), px.data())))
        return {};
    // Start Menu's darken(), with its settings: 50% of the light, the medium
    // vignette (0.80, from 0.45 to 1.30).
    const double light = 0.50, strength = 0.80, inner = 0.45, outer = 1.30;
    std::vector<uint32_t> col(static_cast<std::size_t>(w)), row(static_cast<std::size_t>(h));
    std::vector<double> dx2(static_cast<std::size_t>(w)), dy2(static_cast<std::size_t>(h));
    for (int x = 0; x < w; ++x) {
        const double t = 2.0 * (x + 0.5) / w - 1.0;
        dx2[static_cast<std::size_t>(x)] = t * t;
    }
    for (int y = 0; y < h; ++y) {
        const double t = 2.0 * (y + 0.5) / h - 1.0;
        dy2[static_cast<std::size_t>(y)] = t * t;
    }
    const auto vignette = [&](int x, int y) -> uint64_t {
        const double r = std::sqrt(dx2[static_cast<std::size_t>(x)] + dy2[static_cast<std::size_t>(y)]);
        if (strength <= 0 || r <= inner)
            return 65536;
        double t = std::min(1.0, (r - inner) / (outer - inner));
        t = t * t * (3.0 - 2.0 * t);
        return static_cast<uint64_t>(65536.0 * (1.0 - strength * t));
    };
    const double reach = 0.62 * w;
    for (int x = 0; x < w; ++x) {
        const double t = x < reach ? 1.0 - x / reach : 0.0;
        col[static_cast<std::size_t>(x)] = static_cast<uint32_t>(65536.0 * (1.0 - 0.42 * std::pow(t, 1.5)));
    }
    for (int y = 0; y < h; ++y) {
        const double t = std::fabs(2.0 * (y + 0.5) / h - 1.0);
        row[static_cast<std::size_t>(y)] = static_cast<uint32_t>(65536.0 * light * (1.0 - 0.16 * t * t));
    }
    constexpr uint64_t kGreen = 57672, kBlue = 60948;   // 0.88 and 0.93 of red's, 16.16
    constexpr uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    for (int y = 0; y < h; ++y) {
        uint8_t* p = px.data() + static_cast<std::size_t>(y) * w * 4u;
        const uint64_t ry = row[static_cast<std::size_t>(y)];
        for (int x = 0; x < w; ++x, p += 4) {
            const uint64_t f = (((ry * col[static_cast<std::size_t>(x)]) >> 16) * vignette(x, y)) >> 16;
            const uint64_t dither = (static_cast<uint64_t>(kBayer[y & 3][x & 3]) * 2 + 1) << 11;
            p[0] = static_cast<uint8_t>((p[0] * ((f * kBlue) >> 16) + dither) >> 16);
            p[1] = static_cast<uint8_t>((p[1] * ((f * kGreen) >> 16) + dither) >> 16);
            p[2] = static_cast<uint8_t>((p[2] * f + dither) >> 16);
            p[3] = 255;
        }
    }
    for (std::size_t i = 0; i + 3 < px.size(); i += 4)   // BGRA to RGBA
        std::swap(px[i], px[i + 2]);
    return px;
}
''')

# --- the real mods with the boxes, over Start Menu's own picture -----------
T = edit(T, '''void print_real(const std::wstring& runner, const std::wstring& pictures, const std::wstring& start_back)
{''', '''void print_real(const std::wstring& runner, const std::wstring& pictures, const std::wstring& start_back,
                const std::wstring& menu_back)
{''')
T = edit(T, '''    start_picture(pad_page, 1920, 1080, L"start_real_settings_pad");
}''', '''    start_picture(pad_page, 1920, 1080, L"start_real_settings_pad");
    // 3.5.0: the start menu's look with its dark boxes, over Start Menu's own
    // picture (`menu_back`: its background.jpg, made as Start Menu makes it):
    // the list with Phone Lock Screen highlighted (else the first mod), with
    // the key hints and without them (Open's flag 2); its settings shown; the
    // question on the way out; the pad's hints; other screen sizes.
    if (menu_back.empty())
        return;
    const auto menu_shot = [&](const Page& pg, int w, int h, bool hints, const wchar_t* name) {
        StartMenuPage s;
        s.page = pg;
        s.page.start = true;
        s.page.hints = hints;
        s.keys = start_keys(env.controls);
        s.page.back_key = back_key_name(s.keys);
        s.env = env;
        const auto back = menu_picture(factory.Get(), menu_back, w, h);
        const bool saved = !back.empty() && paint_start(factory.Get(), s, back, w, h, pictures + L"\\\\" + name + L".png");
        std::printf("%s %s.png\\n", saved ? "painted" : "couldn't paint", utf8(name).c_str());
    };
    {
        const auto back = menu_picture(factory.Get(), menu_back, 2560, 1440);
        const bool saved = !back.empty() && save_png(factory.Get(), pictures + L"\\\\menu_back_2560x1440.png", back, 2560, 1440);
        std::printf("%s menu_back_2560x1440.png\\n", saved ? "painted" : "couldn't paint");
    }
    Page lock = page;
    lock.mod = index_of("Phone Lock Screen");   // its name since its modsettings.ini (2026-12-21)
    if (page.mods.empty() || page.mods[static_cast<std::size_t>(lock.mod)].name != "Phone Lock Screen")
        lock.mod = index_of("PhoneLockScreen");
    menu_shot(lock, 2560, 1440, true, L"start350_boxes_2560x1440");
    menu_shot(lock, 2560, 1440, false, L"start350_nohints_2560x1440");
    Page lock_settings = lock;
    open_window(lock_settings);
    menu_shot(lock_settings, 2560, 1440, true, L"start350_boxes_settings_2560x1440");
    menu_shot(lock_settings, 2560, 1440, false, L"start350_nohints_settings_2560x1440");
    menu_shot(turned, 2560, 1440, true, L"start350_boxes_leave_2560x1440");
    Page lock_pad = lock;
    lock_pad.pad = true;
    menu_shot(lock_pad, 2560, 1440, true, L"start350_boxes_pad_2560x1440");
    menu_shot(lock, 1920, 1080, true, L"start350_boxes_1920x1080");
    menu_shot(lock, 3440, 1440, true, L"start350_boxes_3440x1440");
    menu_shot(lock, 1280, 1024, true, L"start350_boxes_1280x1024");
}''')
T = edit(T, '''        print_real(argv[2], argc >= 4 ? argv[3] : L"", argc >= 5 ? argv[4] : L"");''',
         '''        print_real(argv[2], argc >= 4 ? argv[3] : L"", argc >= 5 ? argv[4] : L"", argc >= 6 ? argv[5] : L"");''')
