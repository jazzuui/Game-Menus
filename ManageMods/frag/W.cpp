// ----------------------------------------- the page in a picture (3.4.0) ----
// The page drawn by the processor into a picture in memory: the start
// menu's (Start Menu hands Manage Mods its picture before the game has
// loaded, when there is no VISE overlay to draw with) and the offline
// test's. Text by GDI.

// A picture's pixels: rows of four bytes a pixel, top down, `stride` bytes
// from a row to the next. Red and blue where `ri` and `bi` say (RGBA: 0 and
// 2; BGRA: 2 and 0), green second; the fourth byte is left as it is.
struct PixelCanvas {
    uint8_t* px = nullptr;
    int w = 0, h = 0;
    std::ptrdiff_t stride = 0;
    int ri = 0, bi = 2;
    std::vector<Box> clips;

    PixelCanvas() = default;
    PixelCanvas(uint8_t* pixels, int width, int height, std::ptrdiff_t row_bytes, bool bgra)
        : px(pixels), w(width), h(height), stride(row_bytes), ri(bgra ? 2 : 0), bi(bgra ? 0 : 2)
    {
    }
    PixelCanvas(const PixelCanvas&) = delete;
    PixelCanvas& operator=(const PixelCanvas&) = delete;

    Box clip() const
    {
        Box c{0, 0, static_cast<double>(w), static_cast<double>(h)};
        for (const Box& b : clips) {
            const double x0 = std::max(c.x, b.x), y0 = std::max(c.y, b.y);
            const double x1 = std::min(c.x + c.w, b.x + b.w), y1 = std::min(c.y + c.h, b.y + b.h);
            c = {x0, y0, std::max(0.0, x1 - x0), std::max(0.0, y1 - y0)};
        }
        return c;
    }
    void blend(int x, int y, float r, float g, float b, float a)
    {
        if (!px || x < 0 || y < 0 || x >= w || y >= h || a <= 0.0f)
            return;
        a = std::min(a, 1.0f);
        uint8_t* p = px + static_cast<std::ptrdiff_t>(y) * stride + static_cast<std::ptrdiff_t>(x) * 4;
        const auto mix = [a](uint8_t& to, float c) {
            to = static_cast<uint8_t>(std::clamp(to * (1.0f - a) + c * 255.0f * a + 0.5f, 0.0f, 255.0f));
        };
        mix(p[ri], r);
        mix(p[1], g);
        mix(p[bi], b);
    }
    template <typename Fn>
    void each(const Box& b, float rounding, Fn fn)
    {
        const Box c = clip();
        const int x0 = static_cast<int>(std::ceil(std::max(b.x, c.x) - 0.5));
        const int y0 = static_cast<int>(std::ceil(std::max(b.y, c.y) - 0.5));
        const int x1 = static_cast<int>(std::floor(std::min(b.x + b.w, c.x + c.w) - 0.5));
        const int y1 = static_cast<int>(std::floor(std::min(b.y + b.h, c.y + c.h) - 0.5));
        const double r = std::min<double>({rounding, b.w / 2.0, b.h / 2.0});
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const double px_ = x + 0.5, py = y + 0.5;
                if (r > 0.0) {
                    const double cx = std::clamp(px_, b.x + r, b.x + b.w - r);
                    const double cy = std::clamp(py, b.y + r, b.y + b.h - r);
                    if ((px_ - cx) * (px_ - cx) + (py - cy) * (py - cy) > r * r)
                        continue;
                }
                fn(x, y);
            }
        }
    }
    void fill(const Box& b, Rgba c, float rounding)
    {
        if (rounding > 0.0f) {
            each(b, rounding, [&](int x, int y) { blend(x, y, c.r, c.g, c.b, c.a); });
            return;
        }
        // A square box (3.5.0: the start menu's big dark boxes), row by row:
        // the pixels each() takes, the same sums blend() makes.
        if (!px || c.a <= 0.0f)
            return;
        const Box k = clip();
        const int x0 = std::max(0, static_cast<int>(std::ceil(std::max(b.x, k.x) - 0.5)));
        const int y0 = std::max(0, static_cast<int>(std::ceil(std::max(b.y, k.y) - 0.5)));
        const int x1 = std::min(w - 1, static_cast<int>(std::floor(std::min(b.x + b.w, k.x + k.w) - 0.5)));
        const int y1 = std::min(h - 1, static_cast<int>(std::floor(std::min(b.y + b.h, k.y + k.h) - 0.5)));
        const float a = std::min(c.a, 1.0f), keep = 1.0f - a;
        const float add_r = c.r * 255.0f * a, add_g = c.g * 255.0f * a, add_b = c.b * 255.0f * a;
        for (int y = y0; y <= y1; ++y) {
            uint8_t* p = px + static_cast<std::ptrdiff_t>(y) * stride + static_cast<std::ptrdiff_t>(x0) * 4;
            for (int x = x0; x <= x1; ++x, p += 4) {
                p[ri] = static_cast<uint8_t>(std::clamp(p[ri] * keep + add_r + 0.5f, 0.0f, 255.0f));
                p[1] = static_cast<uint8_t>(std::clamp(p[1] * keep + add_g + 0.5f, 0.0f, 255.0f));
                p[bi] = static_cast<uint8_t>(std::clamp(p[bi] * keep + add_b + 0.5f, 0.0f, 255.0f));
            }
        }
    }
    // From `left` at the box's left edge to `right` at its right one.
    void fade(const Box& b, Rgba left, Rgba right)
    {
        if (b.w <= 0.0)
            return;
        each(b, 0.0f, [&](int x, int y) {
            const float t = std::clamp(static_cast<float>((x + 0.5 - b.x) / b.w), 0.0f, 1.0f);
            blend(x, y, left.r + (right.r - left.r) * t, left.g + (right.g - left.g) * t,
                  left.b + (right.b - left.b) * t, left.a + (right.a - left.a) * t);
        });
    }
    void outline(const Box& b, Rgba c, float rounding, float t)
    {
        // Between the box grown by half the line and the box shrunk by it.
        const Box outer{b.x - t / 2, b.y - t / 2, b.w + t, b.h + t};
        const Box inner{b.x + t / 2, b.y + t / 2, b.w - t, b.h - t};
        const double ri_ = std::max(0.0, std::min<double>({rounding - t / 2.0, inner.w / 2.0, inner.h / 2.0}));
        each(outer, rounding + t / 2, [&](int x, int y) {
            const double px_ = x + 0.5, py = y + 0.5;
            if (inner.w > 0 && inner.h > 0 && px_ > inner.x && px_ < inner.x + inner.w && py > inner.y &&
                py < inner.y + inner.h) {
                const double cx = std::clamp(px_, inner.x + ri_, inner.x + inner.w - ri_);
                const double cy = std::clamp(py, inner.y + ri_, inner.y + inner.h - ri_);
                if ((px_ - cx) * (px_ - cx) + (py - cy) * (py - cy) <= ri_ * ri_)
                    return;
            }
            blend(x, y, c.r, c.g, c.b, c.a);
        });
    }
    // A small RGBA picture stretched over the box, read between its pixels
    // (with its see-through parts when `see_through`).
    void picture(const Box& b, const std::vector<uint8_t>& src, int sw, int sh, bool see_through = false)
    {
        each(b, 0.0f, [&](int x, int y) {
            const double u = (x + 0.5 - b.x) / b.w * sw - 0.5, v = (y + 0.5 - b.y) / b.h * sh - 0.5;
            const int x0 = std::clamp(static_cast<int>(std::floor(u)), 0, sw - 1), x1 = std::min(x0 + 1, sw - 1);
            const int y0 = std::clamp(static_cast<int>(std::floor(v)), 0, sh - 1), y1 = std::min(y0 + 1, sh - 1);
            const double fx = std::clamp(u - std::floor(u), 0.0, 1.0), fy = std::clamp(v - std::floor(v), 0.0, 1.0);
            float c[4];
            for (int i = 0; i < 4; ++i) {
                const auto at = [&](int xx, int yy) { return src[(static_cast<std::size_t>(yy) * sw + xx) * 4u + i]; };
                const double top = at(x0, y0) * (1 - fx) + at(x1, y0) * fx;
                const double bottom = at(x0, y1) * (1 - fx) + at(x1, y1) * fx;
                c[i] = static_cast<float>((top * (1 - fy) + bottom * fy) / 255.0);
            }
            blend(x, y, c[0], c[1], c[2], see_through ? c[3] : 1.0f);
        });
    }
};

// Text by GDI. The game's look: Segoe UI sized as VISE's overlay (ImGui)
// sizes it (the whole line's height). The start menu's: Bahnschrift, Start
// Menu's own (Segoe UI when Windows hasn't it), fitted to Segoe UI's capitals
// (the page places words by them: 0.526 of the size high, their top 0.285 of
// it below the text's top).
struct GdiText {
    HDC dc = CreateCompatibleDC(nullptr);
    struct Font {
        bool start;
        int size;            // the size asked, in 1/64 pixels
        int32_t weight;
        HFONT font;
        double shift;        // how far below the text's top GDI's line starts, in pixels
    };
    std::vector<Font> fonts;
    // The start look's faces (regular, semibold, bold): their line height
    // for a size, and where their capitals' top is, measured once.
    struct Fit {
        bool tried = false;
        bool found = false;  // Bahnschrift is there
        double height = 1.0; // the line's height (GDI's) for a size of 1
        double top = 0.0;    // the capitals' top below the line's top, for a size of 1
    };
    Fit fits[3];
    // The picture the words are drawn into first (white on black), kept.
    HBITMAP bitmap = nullptr;
    void* bits = nullptr;
    int bw = 0, bh = 0;

    GdiText() = default;
    GdiText(const GdiText&) = delete;
    GdiText& operator=(const GdiText&) = delete;
    ~GdiText()
    {
        for (const Font& f : fonts)
            DeleteObject(f.font);
        if (bitmap)
            DeleteObject(bitmap);
        DeleteDC(dc);
    }

    static int face_index(int32_t weight)
    {
        return weight == VISE_TEXT_WEIGHT_BOLD ? 2 : weight == VISE_TEXT_WEIGHT_SEMIBOLD ? 1 : 0;
    }
    static HFONT make(int height, int32_t weight, bool start)
    {
        const int i = face_index(weight);
        const wchar_t* face = start ? (i == 1 ? L"Bahnschrift SemiBold" : L"Bahnschrift") : L"Segoe UI";
        const int w = i == 2 ? FW_BOLD : i == 1 ? FW_SEMIBOLD : FW_NORMAL;
        return CreateFontW(height, 0, 0, 0, w, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
    }
    // Measures Bahnschrift's face for `weight` (once).
    const Fit& fit(int32_t weight)
    {
        Fit& f = fits[face_index(weight)];
        if (f.tried)
            return f;
        f.tried = true;
        constexpr int kRef = 1000;
        HFONT font = make(kRef, weight, true);
        if (!font)
            return f;
        HGDIOBJ old = SelectObject(dc, font);
        wchar_t name[LF_FACESIZE] = {};
        GetTextFaceW(dc, LF_FACESIZE, name);
        TEXTMETRICW tm{};
        GLYPHMETRICS gm{};
        const MAT2 one{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
        if (_wcsnicmp(name, L"Bahnschrift", 11) == 0 && GetTextMetricsW(dc, &tm) &&
            GetGlyphOutlineW(dc, L'H', GGO_METRICS, &gm, 0, nullptr, &one) != GDI_ERROR && gm.gmptGlyphOrigin.y > 0) {
            // Capitals 0.526 of the size high: the line's height for a size of 1.
            const double cap = gm.gmptGlyphOrigin.y / static_cast<double>(kRef);   // for a line 1 high
            f.height = 0.526 / cap;
            f.top = (tm.tmAscent - gm.gmptGlyphOrigin.y) / static_cast<double>(kRef) * f.height;
            f.found = true;
        }
        SelectObject(dc, old);
        DeleteObject(font);
        return f;
    }
    // The font for a size and weight, and how far below the text's top its
    // line starts.
    const Font* font(float size, int32_t weight, bool start)
    {
        if (start && !fit(weight).found)
            start = false;   // no Bahnschrift: Segoe UI, as the game's look
        const int key = static_cast<int>(std::lround(size * 64.0f));
        for (const Font& f : fonts) {
            if (f.start == start && f.size == key && f.weight == weight)
                return &f;
        }
        int height = static_cast<int>(std::lround(size));
        double shift = 0.0;
        if (start) {
            const Fit& t = fit(weight);
            height = std::max(1, static_cast<int>(std::lround(size * t.height)));
            shift = 0.285 * size - t.top * size;
        }
        HFONT made = make(std::max(1, height), weight, start);
        if (!made)
            return nullptr;
        if (fonts.size() >= 48) {   // a few sizes are used; never many
            DeleteObject(fonts.front().font);
            fonts.erase(fonts.begin());
        }
        fonts.push_back({start, key, weight, made, shift});
        return &fonts.back();
    }
    void measure(const std::string& s, float size, int32_t weight, float& w, float& h, bool start = false)
    {
        w = 0.0f;
        h = size;
        const Font* f = font(size, weight, start);
        if (!f)
            return;
        HGDIOBJ old = SelectObject(dc, f->font);
        const std::wstring text = from_utf8(s);
        SIZE extent{};
        GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &extent);
        SelectObject(dc, old);
        w = static_cast<float>(extent.cx);
        if (!start)
            h = static_cast<float>(extent.cy);
    }
    void draw(PixelCanvas& canvas, double x, double y, const std::string& s, float size, int32_t weight, Rgba c,
              bool start = false)
    {
        const Font* f = font(size, weight, start);
        if (!f || s.empty())
            return;
        HGDIOBJ old_font = SelectObject(dc, f->font);
        const std::wstring text = from_utf8(s);
        SIZE extent{};
        GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &extent);
        const int w = static_cast<int>(extent.cx) + 4, h = static_cast<int>(extent.cy) + 4;
        if (w > bw || h > bh) {
            if (bitmap)
                DeleteObject(bitmap);
            bw = std::max(w, bw);
            bh = std::max(h, bh);
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof info.bmiHeader;
            info.bmiHeader.biWidth = bw;
            info.bmiHeader.biHeight = -bh;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            bits = nullptr;
            bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (!bitmap) {
                bw = bh = 0;
                SelectObject(dc, old_font);
                return;
            }
        }
        HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
        auto* px = static_cast<uint8_t*>(bits);
        for (int j = 0; j < h; ++j)
            std::memset(px + static_cast<std::size_t>(j) * bw * 4u, 0, static_cast<std::size_t>(w) * 4u);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        TextOutW(dc, 0, 0, text.c_str(), static_cast<int>(text.size()));
        GdiFlush();
        const Box clip = canvas.clip();
        const double top = y + f->shift;
        for (int j = 0; j < h; ++j) {
            for (int i = 0; i < w; ++i) {
                const int cx = static_cast<int>(std::lround(x)) + i, cy = static_cast<int>(std::lround(top)) + j;
                if (cx + 0.5 < clip.x || cx + 0.5 > clip.x + clip.w || cy + 0.5 < clip.y || cy + 0.5 > clip.y + clip.h)
                    continue;
                const float cover = px[(static_cast<std::size_t>(j) * bw + i) * 4u + 1] / 255.0f;
                if (cover > 0.0f)
                    canvas.blend(cx, cy, c.r, c.g, c.b, c.a * cover);
            }
        }
        SelectObject(dc, old_bitmap);
        SelectObject(dc, old_font);
    }
};

// A painter drawing into `canvas` with `text`'s words: the game's look over
// its backdrop and palms (`backdrop`), or (`start_look`) the start menu's
// over what the picture holds already.
Painter cpu_painter(PixelCanvas& canvas, GdiText& text, bool backdrop, bool start_look)
{
    Painter paint;
    paint.start_look = start_look;
    paint.fill = [&canvas](const Box& b, Rgba c, float r) { canvas.fill(b, c, r); };
    paint.outline = [&canvas](const Box& b, Rgba c, float r, float t) { canvas.outline(b, c, r, t); };
    paint.text = [&canvas, &text, start_look](double x, double y, const std::string& s, float size, int32_t weight,
                                              Rgba c) { text.draw(canvas, x, y, s, size, weight, c, start_look); };
    paint.measure = [&text, start_look](const std::string& s, float size, int32_t weight, float& w, float& h) {
        text.measure(s, size, weight, w, h, start_look);
    };
    paint.backdrop = [&canvas, backdrop](const Box& b) {
        if (!backdrop)
            return false;
        static const auto pixels = make_backdrop(128, 72);
        canvas.picture(b, pixels, 128, 72);
        return true;
    };
    paint.palms = [&canvas, backdrop](const Box& b) {
        if (!backdrop)
            return false;
        static const auto pixels = make_palms();
        canvas.picture(b, pixels, static_cast<int>(kPalmW), static_cast<int>(kPalmH), true);
        return true;
    };
    // The start menu's highlight fades smoothly (the game's look keeps its
    // strips, as VISE before 0.9 draws them).
    if (start_look)
        paint.fade = [&canvas](const Box& b, Rgba l, Rgba r) { canvas.fade(b, l, r); };
    return paint;
}
