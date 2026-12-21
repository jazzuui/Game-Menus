// ------------------------------------- around VODKA's settings (3.3.0) ----

// A key's value in an ini file's text (any section; ; and # start notes);
// empty when it isn't there.
std::string ini_value(const std::string& text, const std::string& key)
{
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string name = line.substr(0, eq);
        while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back())))
            name.pop_back();
        std::size_t lead = 0;
        while (lead < name.size() && std::isspace(static_cast<unsigned char>(name[lead])))
            ++lead;
        name.erase(0, lead);
        if (name.empty() || name[0] == ';' || name[0] == '#' || lower_ascii(name) != lower_ascii(key))
            continue;
        std::string value = line.substr(eq + 1);
        const std::size_t note = value.find_first_of(";#");
        if (note != std::string::npos)
            value.erase(note);
        while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())))
            value.pop_back();
        lead = 0;
        while (lead < value.size() && std::isspace(static_cast<unsigned char>(value[lead])))
            ++lead;
        return value.substr(lead);
    }
    return {};
}

// VODKA's "Settings menu size" (menu_scale; LARP_MENU_SCALE) as a percent,
// read as VODKA reads it: "default" (100), 75 to 115, with or without %, or
// 0.75 to 1.15. 0: not one of these.
int menu_percent(const std::string& text)
{
    std::string t = lower_ascii(text);
    while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back())))
        t.pop_back();
    std::size_t lead = 0;
    while (lead < t.size() && std::isspace(static_cast<unsigned char>(t[lead])))
        ++lead;
    t.erase(0, lead);
    if (t.empty())
        return 0;
    if (t == "default")
        return 100;
    const bool percent = t.back() == '%';
    if (percent)
        t.pop_back();
    while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back())))
        t.pop_back();
    if (t.empty())
        return 0;
    char* end = nullptr;
    const double v = std::strtod(t.c_str(), &end);
    if (!end || *end != '\0' || !std::isfinite(v))
        return 0;
    if (!percent && v >= 75.0 && v <= 115.0)
        return static_cast<int>(std::lround(v));
    const double factor = percent ? v / 100.0 : v;
    if (factor >= 0.75 && factor <= 1.15)
        return static_cast<int>(std::lround(factor * 100.0));
    return 0;
}

// VODKA's settings (F10) on the screen (w x h pixels): their 1060 x 630
// panel fitted as VODKA fits it (to 1600 x 900, a margin of 12 there, their
// size in percent), in the middle.
constexpr float kVodkaPanelW = 1060.0f, kVodkaPanelH = 630.0f;
constexpr float kAroundDim = 0.35f;     // the page around them darkens: they have the keys, the mouse, the pad

Box vodka_settings_box(float w, float h, int percent)
{
    const auto width = static_cast<uint32_t>(std::max(0.0f, std::round(w)));
    const auto height = static_cast<uint32_t>(std::max(0.0f, std::round(h)));
    if (width == 0 || height == 0)
        return {};
    const float base = std::min(width / 1600.0f, height / 900.0f);
    const auto margin = static_cast<uint32_t>(std::round(12.0f * base));
    if (width <= 2 * margin || height <= 2 * margin)
        return {0.0, 0.0, static_cast<double>(width), static_cast<double>(height)};
    const float scale = std::min({base * (std::clamp(percent, 75, 115) / 100.0f),
                                  static_cast<float>(width - 2 * margin) / kVodkaPanelW,
                                  static_cast<float>(height - 2 * margin) / kVodkaPanelH});
    const auto pw = static_cast<uint32_t>(std::max(1.0f, std::round(kVodkaPanelW * scale)));
    const auto ph = static_cast<uint32_t>(std::max(1.0f, std::round(kVodkaPanelH * scale)));
    const uint32_t x = width > pw ? (width - pw) / 2 : 0;
    const uint32_t y = height > ph ? (height - ph) / 2 : 0;
    return {static_cast<double>(x), static_cast<double>(y), static_cast<double>(std::min(pw, width)),
            static_cast<double>(std::min(ph, height))};
}

// The screen (w x h) but `hole`: up to four boxes, above, below, left and
// right of it.
std::vector<Box> bands_around(const Box& hole, float w, float h)
{
    std::vector<Box> out;
    const double x0 = std::clamp(hole.x, 0.0, static_cast<double>(w));
    const double y0 = std::clamp(hole.y, 0.0, static_cast<double>(h));
    const double x1 = std::clamp(hole.x + hole.w, x0, static_cast<double>(w));
    const double y1 = std::clamp(hole.y + hole.h, y0, static_cast<double>(h));
    if (y0 > 0.0)
        out.push_back({0.0, 0.0, static_cast<double>(w), y0});
    if (y1 < h)
        out.push_back({0.0, y1, static_cast<double>(w), h - y1});
    if (x0 > 0.0 && y1 > y0)
        out.push_back({0.0, y0, x0, y1 - y0});
    if (x1 < w && y1 > y0)
        out.push_back({x1, y0, w - x1, y1 - y0});
    return out;
}

// ------------------------------------------ Call for a Race's icon (3.3.0) ----

// The tile's icon (size x size, RGBA): a pink rounded square with a
// chequered flag on a pole, as Street Scene's races are shown.
std::vector<uint8_t> race_icon(uint32_t size)
{
    std::vector<uint8_t> rgba(static_cast<std::size_t>(size) * size * 4u, 0);
    const double u = size / 128.0;   // drawn on a 128 grid
    for (uint32_t y = 0; y < size; ++y) {
        for (uint32_t x = 0; x < size; ++x) {
            // 4 x 4 samples a pixel
            double a = 0.0, r = 0.0, g = 0.0, b = 0.0;
            for (int sy = 0; sy < 4; ++sy) {
                for (int sx = 0; sx < 4; ++sx) {
                    const double px = (x + (sx + 0.5) / 4.0) / u, py = (y + (sy + 0.5) / 4.0) / u;
                    // the rounded square: 2..126, corners of 22
                    const double cx = std::clamp(px, 24.0, 104.0), cy = std::clamp(py, 24.0, 104.0);
                    const double d = std::hypot(px - cx, py - cy) - 22.0;
                    if (d > 0.0)
                        continue;
                    double cr = 250, cg = 70, cb = 140;
                    const bool pole = px >= 24.0 && px < 28.5 && py >= 26.0 && py < 108.0;
                    const bool flag = px >= 30.0 && px < 102.0 && py >= 30.0 && py < 90.0;
                    if (pole) {
                        cr = 20, cg = 20, cb = 28;
                    } else if (flag) {
                        const int col = static_cast<int>((px - 30.0) / 12.0), row = static_cast<int>((py - 30.0) / 12.0);
                        if ((col + row) % 2 == 0)
                            cr = 255, cg = 255, cb = 255;
                        else
                            cr = 20, cg = 20, cb = 28;
                    }
                    a += 1.0;
                    r += cr;
                    g += cg;
                    b += cb;
                }
            }
            uint8_t* p = &rgba[(static_cast<std::size_t>(y) * size + x) * 4u];
            if (a > 0.0) {
                p[0] = static_cast<uint8_t>(std::lround(r / a));
                p[1] = static_cast<uint8_t>(std::lround(g / a));
                p[2] = static_cast<uint8_t>(std::lround(b / a));
                p[3] = static_cast<uint8_t>(std::lround(a / 16.0 * 255.0));
            }
        }
    }
    return rgba;
}
