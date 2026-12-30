// ------------------------------------------------------------ drawing ----

struct Box {
    double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
};

struct Rgba {
    float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
};

struct Painter {
    std::function<void(const Box&, Rgba, float rounding)> fill;
    std::function<void(const Box&, Rgba, float rounding, float thickness)> outline;
    // Text with its top left at x, y.
    std::function<void(double x, double y, const std::string&, float size, int32_t weight, Rgba)> text;
    std::function<void(const std::string&, float size, int32_t weight, float& w, float& h)> measure;
    // Draws the backdrop picture over the box; false: there is none.
    std::function<bool(const Box&)> backdrop;
    // A box going from `left` at its left edge to `right` at its right one
    // (VISE 0.9's gradient). None: drawn in thin strips.
    std::function<void(const Box&, Rgba left, Rgba right)> fade;
    // Draws the palms of the game's Settings page over the box (the part of
    // the screen they stand in); false: there are none.
    std::function<bool(const Box&)> palms;
    // The start menu's look (3.4.0): the page opened from the Start Menu mod
    // before the game loads, drawn over the menu's sunset in its colours.
    bool start_look = false;
};

// The game's Settings page, measured (VISE's ui_kit_look.luau, 1041 high,
// here in 1080-high units): words, the ink on a highlight, the pink rule.
const Rgba kText{249 / 255.0f, 249 / 255.0f, 249 / 255.0f, 1.0f};
const Rgba kInk{32 / 255.0f, 32 / 255.0f, 44 / 255.0f, 1.0f};
const Rgba kPink{253 / 255.0f, 138 / 255.0f, 180 / 255.0f, 1.0f};
// The settings window and the question on the way out: a deep purple.
const Rgba kSheet{38 / 255.0f, 20 / 255.0f, 48 / 255.0f, 0.985f};

// The page's colours: the game's Settings page, or (3.4.0) the start menu's
// (Start Menu's own: words white, the rows away from the highlight dim, a
// plum highlight with a coral glint, coral for the game's pink; its sunset
// shows behind, darkened).
struct Look {
    bool start = false;
    Rgba text;      // words
    Rgba dim;       // a list's words away from the highlight
    Rgba lit;       // words on the highlight
    Rgba ink;       // dark words on a light cap (a key's)
    Rgba accent;    // the game's pink, the start menu's coral
    Rgba sheet;     // the question on the way out
};
const Look kGameLook{false, kText, kText, kInk, kInk, kPink, kSheet};
const Look kStartLook{true,
                      {1.0f, 1.0f, 1.0f, 1.0f},
                      {166 / 255.0f, 160 / 255.0f, 172 / 255.0f, 1.0f},
                      {1.0f, 1.0f, 1.0f, 1.0f},
                      {40 / 255.0f, 16 / 255.0f, 36 / 255.0f, 1.0f},
                      {245 / 255.0f, 126 / 255.0f, 86 / 255.0f, 1.0f},
                      {34 / 255.0f, 13 / 255.0f, 30 / 255.0f, 1.0f}};   // 3.5.0: opaque (was 0.96: the info showed through)
// The start menu's highlight: plum, from dark at its left to lighter, a
// little see-through.
const Rgba kPlumLeft{0x3d / 255.0f, 0x1a / 255.0f, 0x37 / 255.0f, 0.86f};
const Rgba kPlumRight{0x6b / 255.0f, 0x24 / 255.0f, 0x43 / 255.0f, 0.86f};
// The start menu's look (3.5.0): each part of the page in a dark box, all
// alike, so its words read over the sunset; the key hints in Start Menu's
// own grey, as its Saves page has them, smaller and on the picture, with no
// box behind them.
// The boxes: plum, a coral line along their tops, no box behind the title.
const Rgba kBoxFill{34 / 255.0f, 12 / 255.0f, 30 / 255.0f, 0.82f};
const Rgba kBoxTop{245 / 255.0f, 126 / 255.0f, 86 / 255.0f, 1.0f};
const Rgba kHintGrey{140 / 255.0f, 134 / 255.0f, 148 / 255.0f, 1.0f};

const Look& look_of(const Painter& paint)
{
    return paint.start_look ? kStartLook : kGameLook;
}

Rgba alpha(Rgba c, float a)
{
    c.a *= a;
    return c;
}

// The game's Settings page behind its words, measured on the game's own
// frames (1920 x 1080): its purple in 16 x 9 cells, brightest at the top
// right, darkest at the bottom left.
const uint8_t kBackGrid[9][16][3] = {
    {{97, 61, 104}, {102, 63, 108}, {106, 65, 110}, {111, 67, 113}, {115, 68, 116}, {120, 70, 119}, {124, 72, 122}, {128, 74, 125},
     {132, 76, 127}, {136, 77, 129}, {140, 79, 132}, {144, 80, 134}, {145, 81, 135}, {145, 81, 135}, {145, 81, 135}, {146, 82, 136}},
    {{91, 58, 100}, {94, 60, 102}, {98, 61, 105}, {102, 63, 108}, {106, 65, 111}, {111, 67, 113}, {115, 69, 116}, {120, 70, 119},
     {124, 72, 122}, {129, 74, 125}, {133, 76, 127}, {137, 78, 130}, {141, 80, 132}, {144, 81, 134}, {145, 81, 135}, {145, 81, 135}},
    {{86, 55, 94}, {88, 56, 97}, {91, 58, 99}, {93, 59, 102}, {99, 62, 105}, {103, 64, 108}, {107, 65, 111}, {112, 67, 114},
     {116, 69, 117}, {121, 71, 119}, {125, 73, 122}, {130, 75, 125}, {134, 76, 128}, {138, 78, 131}, {142, 80, 133}, {144, 81, 134}},
    {{82, 52, 91}, {85, 54, 93}, {87, 56, 96}, {90, 57, 98}, {93, 59, 101}, {96, 60, 103}, {99, 62, 106}, {104, 64, 109},
     {109, 66, 112}, {112, 67, 114}, {118, 70, 117}, {123, 72, 121}, {127, 74, 124}, {131, 75, 126}, {135, 77, 129}, {139, 78, 131}},
    {{78, 50, 87}, {80, 51, 89}, {82, 52, 91}, {85, 54, 94}, {88, 56, 96}, {90, 57, 99}, {93, 59, 101}, {96, 61, 104},
     {100, 62, 107}, {104, 64, 109}, {108, 66, 112}, {115, 68, 116}, {120, 71, 119}, {123, 72, 121}, {127, 74, 124}, {131, 75, 126}},
    {{74, 47, 84}, {76, 49, 86}, {78, 50, 88}, {81, 51, 90}, {83, 53, 92}, {86, 54, 94}, {88, 56, 97}, {91, 58, 99},
     {94, 59, 102}, {96, 61, 104}, {100, 62, 107}, {106, 65, 110}, {111, 67, 113}, {115, 68, 116}, {119, 70, 119}, {124, 72, 121}},
    {{69, 45, 81}, {72, 46, 82}, {74, 47, 84}, {76, 49, 86}, {79, 50, 88}, {81, 52, 90}, {84, 53, 92}, {86, 55, 95},
     {89, 56, 98}, {92, 58, 100}, {94, 59, 102}, {98, 61, 105}, {103, 63, 108}, {107, 65, 111}, {110, 66, 112}, {116, 69, 116}},
    {{67, 43, 79}, {68, 44, 80}, {70, 45, 81}, {72, 46, 83}, {74, 48, 85}, {77, 49, 86}, {79, 50, 88}, {81, 52, 90},
     {83, 53, 92}, {87, 55, 96}, {89, 56, 97}, {93, 59, 101}, {95, 60, 103}, {98, 61, 105}, {103, 63, 108}, {108, 65, 111}},
    {{67, 43, 79}, {67, 43, 79}, {67, 43, 79}, {68, 44, 80}, {70, 45, 81}, {73, 46, 83}, {75, 48, 85}, {77, 49, 87},
     {79, 50, 88}, {81, 52, 90}, {85, 54, 93}, {87, 55, 95}, {90, 57, 98}, {93, 59, 101}, {95, 60, 102}, {99, 62, 106}},
};

// The backdrop: that purple, smoothly between the cells' middles.
std::vector<uint8_t> make_backdrop(uint32_t w, uint32_t h)
{
    std::vector<uint8_t> rgba(static_cast<std::size_t>(w) * h * 4u);
    for (uint32_t y = 0; y < h; ++y) {
        const double gy = std::clamp((y + 0.5) / h * 9.0 - 0.5, 0.0, 8.0);
        const int y0 = std::min(static_cast<int>(gy), 7);
        const double fy = gy - y0;
        for (uint32_t x = 0; x < w; ++x) {
            const double gx = std::clamp((x + 0.5) / w * 16.0 - 0.5, 0.0, 15.0);
            const int x0 = std::min(static_cast<int>(gx), 14);
            const double fx = gx - x0;
            uint8_t* p = &rgba[(static_cast<std::size_t>(y) * w + x) * 4u];
            for (int i = 0; i < 3; ++i) {
                const double top = kBackGrid[y0][x0][i] * (1 - fx) + kBackGrid[y0][x0 + 1][i] * fx;
                const double bottom = kBackGrid[y0 + 1][x0][i] * (1 - fx) + kBackGrid[y0 + 1][x0 + 1][i] * fx;
                p[i] = static_cast<uint8_t>(std::clamp(top * (1 - fy) + bottom * fy + 0.5, 0.0, 255.0));
            }
            p[3] = 255;
        }
    }
    return rgba;
}

// The palms, as a picture (kPalmW x kPalmH): their ink, see-through
// between them.
std::vector<uint8_t> make_palms()
{
    std::vector<uint8_t> rgba(static_cast<std::size_t>(kPalmW) * kPalmH * 4u, 0);
    std::size_t at = 0;
    for (std::size_t i = 0; i + 1 < sizeof kPalmRuns && at < static_cast<std::size_t>(kPalmW) * kPalmH; i += 2) {
        const uint8_t level = kPalmRuns[i + 1];
        for (uint8_t n = 0; n < kPalmRuns[i] && at < static_cast<std::size_t>(kPalmW) * kPalmH; ++n, ++at) {
            uint8_t* p = &rgba[at * 4u];
            p[0] = kPalmInk[0];
            p[1] = kPalmInk[1];
            p[2] = kPalmInk[2];
            p[3] = static_cast<uint8_t>(std::lround(std::min(level, uint8_t{15}) / 15.0 * kPalmAlpha * 255.0));
        }
    }
    return rgba;
}

// A box going from one colour at its left edge to another at its right:
// VISE's gradient, or else thin strips.
void fade_box(const Painter& paint, const Box& b, Rgba left, Rgba right)
{
    if (b.w <= 0.0 || b.h <= 0.0)
        return;
    if (paint.fade) {
        paint.fade(b, left, right);
        return;
    }
    const int steps = std::clamp(static_cast<int>(b.w / 6.0), 1, 64);
    for (int i = 0; i < steps; ++i) {
        const float t = (i + 0.5f) / steps;
        const Rgba c{left.r + (right.r - left.r) * t, left.g + (right.g - left.g) * t, left.b + (right.b - left.b) * t,
                     left.a + (right.a - left.a) * t};
        const double x0 = b.x + b.w * i / steps, x1 = b.x + b.w * (i + 1) / steps;
        paint.fill({x0, b.y, x1 - x0, b.h}, c, 0.0f);
    }
}

float smooth(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// The start menu's highlight (3.4.0), as Start Menu draws its rows': plum,
// darker at its left, over 0.78 of the row's height (its middle); it fades
// out over its last `tail` (a smoothstep), and a coral glint 2.5 high runs
// along its foot, coming in over `lead` from its left edge and going out
// with the fade. `s`: pixels a 1080p unit; `lead` and `tail` in those units.
void plum_bar(const Painter& paint, const Box& row, double s, float strength, double lead, double tail)
{
    const double h = row.h * 0.78, y = row.y + (row.h - h) / 2.0;
    const double fade = std::min(tail * s, row.w / 2.0);
    const double x1 = row.x + row.w - fade;   // where the fading starts
    const Rgba left = alpha(kPlumLeft, strength), right = alpha(kPlumRight, strength);
    fade_box(paint, {row.x, y, x1 - row.x, h}, left, right);
    const double glint = 2.5 * s, gy = y + h - glint;
    const Rgba coral = alpha(kStartLook.accent, 0.95f * strength);
    const double in = std::min(lead * s, (x1 - row.x) / 2.0);
    fade_box(paint, {row.x, gy, in, glint}, alpha(coral, 0.0f), coral);
    paint.fill({row.x + in, gy, x1 - row.x - in, glint}, coral, 0.0f);
    const int steps = 10;
    for (int i = 0; i < steps; ++i) {
        const float a0 = 1.0f - smooth(static_cast<float>(i) / steps);
        const float a1 = 1.0f - smooth(static_cast<float>(i + 1) / steps);
        const double sx = x1 + fade * i / steps, sw = fade / steps;
        fade_box(paint, {sx, y, sw, h}, alpha(right, a0), alpha(right, a1));
        fade_box(paint, {sx, gy, sw, glint}, alpha(coral, a0), alpha(coral, a1));
    }
}

// A tab shown or a button highlighted: white (the game's look), or plum with
// the coral glint all along its foot (the start menu's: square).
void lit_box(const Painter& paint, const Box& b, double s, float rounding)
{
    if (!paint.start_look) {
        paint.fill(b, kText, rounding);
        return;
    }
    fade_box(paint, b, kPlumLeft, kPlumRight);
    const double glint = 2.5 * s;
    paint.fill({b.x, b.y + b.h - glint, b.w, glint}, alpha(kStartLook.accent, 0.95f), 0.0f);
}

// A dark box of the start menu's look (3.5.0) behind a part of the page:
// its edges on whole pixels (none if it would be `hair` pixels thin or
// less); `s` pixels a page unit; `top_line`: the coral line along its top.
// The box as drawn.
Box dark_box(const Painter& paint, const Box& b, double hair, double s, bool top_line = true)
{
    const double x0 = std::round(b.x), y0 = std::round(b.y);
    const double x1 = std::round(b.x + b.w), y1 = std::round(b.y + b.h);
    if (x1 - x0 <= 2 * hair || y1 - y0 <= 2 * hair)
        return {};
    const Box d{x0, y0, x1 - x0, y1 - y0};
    paint.fill(d, kBoxFill, 0.0f);
    if (top_line)
        paint.fill({x0, y0, d.w, std::max(1.0, std::round(2 * s))}, kBoxTop, 0.0f);
    return d;
}

// The game's highlight on a row (its Settings page and its pause menu, as
// measured on its frames): white to a little past halfway, that edge leaning
// back toward the row's foot, then fading to about a third at the right end.
// `strength`: how much of it (a row highlighted under the settings window:
// a faint one). In the start menu's look its plum bar (`lead`: from the
// row's left edge to its words).
void highlight(const Painter& paint, const Box& bar, float strength, double s = 1.0, double lead = 31.0)
{
    if (paint.start_look) {
        plum_bar(paint, bar, s, strength, lead, 110.0);
        return;
    }
    const int slices = 12;
    for (int i = 0; i < slices; ++i) {
        const double v = (i + 0.5) / slices;
        const double knee = 0.537 - 0.080 * v;   // where the fading starts, of the row's width
        const double end = std::max(0.30, 1.0 - 1.424 * (1.0 - knee));
        const double y0 = bar.y + bar.h * i / slices, y1 = bar.y + bar.h * (i + 1) / slices;
        const double xk = bar.x + bar.w * knee;
        paint.fill({bar.x, y0, xk - bar.x, y1 - y0}, alpha(kText, strength), 0.0f);
        fade_box(paint, {xk, y0, bar.x + bar.w - xk, y1 - y0}, alpha(kText, strength),
                 alpha(kText, strength * static_cast<float>(end)));
    }
}

// Lines of at most `width`, at most `max_lines` of them (the last one cut
// with an ellipsis when the text goes on).
std::vector<std::string> wrap(const Painter& paint, const std::string& text, float size, int32_t weight, double width,
                              int max_lines)
{
    const auto fits = [&](const std::string& s) {
        float w = 0.0f, h = 0.0f;
        paint.measure(s, size, weight, w, h);
        return w <= width;
    };
    // The words (a word wider than a line in pieces that fit, the pieces
    // after the first with no space before them).
    std::vector<std::pair<std::string, bool>> words;   // a word, and a space before it
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find(' ', start);
        if (end == std::string::npos)
            end = text.size();
        const std::string word = text.substr(start, end - start);
        start = end + 1;
        if (word.empty())
            continue;
        if (fits(word)) {
            words.emplace_back(word, true);
            continue;
        }
        std::string piece;
        bool first = true;
        for (std::size_t i = 0; i < word.size();) {
            const unsigned char c = static_cast<unsigned char>(word[i]);
            const std::size_t n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;   // a UTF-8 character
            const std::string ch = word.substr(i, n);
            i += n;
            if (!piece.empty() && !fits(piece + ch)) {
                words.emplace_back(piece, first);
                first = false;
                piece.clear();
            }
            piece += ch;
        }
        if (!piece.empty())
            words.emplace_back(piece, first);
    }
    std::vector<std::string> lines;
    std::string line;
    std::size_t i = 0;
    for (; i < words.size(); ++i) {
        const std::string longer = line.empty() ? words[i].first : line + (words[i].second ? " " : "") + words[i].first;
        if (line.empty() || fits(longer)) {
            line = longer;
            continue;
        }
        lines.push_back(line);
        line = words[i].first;
        if (static_cast<int>(lines.size()) == max_lines)
            break;
    }
    if (!line.empty() && static_cast<int>(lines.size()) < max_lines)
        lines.push_back(line);
    if (i < words.size() && !lines.empty()) {
        // More than fits: the last line ends in an ellipsis.
        std::string& last = lines.back();
        while (!last.empty() && !fits(last + "\xE2\x80\xA6")) {
            const auto space = last.find_last_of(' ');
            last = space == std::string::npos ? std::string{} : last.substr(0, space);
        }
        last += "\xE2\x80\xA6";
    }
    return lines;
}

// ---- a question over the dimmed screen: this page's on the way out, and Quit's (3.10.0: one drawing for both)
//
// Small, and it names no keys: the ones before were 900 x 500, with words as big as the page's and a row of keys. In
// units of a screen 1080 high, as all of the page.
constexpr double kAskWide = 560, kAskPad = 26, kAskIn = kAskWide - 2 * kAskPad;                 // the window, the room for its words
constexpr double kAskGap = 10, kAskButton = (kAskIn - 2 * kAskGap) / 3, kAskButtonHigh = 38;    // three of them fill that room
constexpr double kAskTitle = 26, kAskWords = 21, kAskPitch = 28, kAskLabel = 20, kAskUnder = 20, kAskUnderPitch = 25;

// Words between its title and its buttons, or under a button.
struct AskLine {
    std::string text;
    int32_t weight = VISE_TEXT_WEIGHT_REGULAR;
    Rgba colour = kText;
    int most = 2;                    // lines at most
};

// Where its parts went: the mouse finds what it points at by them.
struct Asked {
    double scale = 1.0;
    Box window;
    std::vector<Box> buttons;
};

// Pixels a unit: the page's, but not so few that its small words can't be read (a window 720 high: as if it were 864),
// nor so many that it would be wider than the window.
double ask_scale(float W, float H)
{
    return std::min(std::max(std::min(W / 1920.0, H / 1080.0), 0.8), W / (kAskWide + 40.0));
}

// `labels`: its buttons, `lit` the highlighted one. `under`: what each of them does; the window has room for the
// longest, so it stays as it is while the highlight goes from button to button.
Asked draw_question(const Painter& paint, float W, float H, const std::string& title, const std::vector<AskLine>& body,
                    const std::vector<std::string>& labels, int lit, const std::vector<AskLine>& under)
{
    Asked L;
    const Look& lk = look_of(paint);
    const double s = L.scale = ask_scale(W, H);
    const auto px = [&](double v) { return static_cast<float>(v * s); };
    const auto caps = [](double size) { return 0.526 * size; };   // Segoe UI's capitals
    const auto lines_in = [&](const AskLine& l, double size) {
        return wrap(paint, l.text, px(size), l.weight, kAskIn * s, l.most);
    };
    // What goes where, down from the window's top (words by the top of their capitals): the title, its rule, the
    // words, the buttons, what the highlighted one does.
    const double title_at = 25, rule_at = 50;
    double y = 74, end = rule_at;   // where the next goes, and where the last one ended
    std::vector<std::pair<double, std::vector<std::string>>> said;
    for (const AskLine& l : body) {
        said.emplace_back(y, lines_in(l, kAskWords));
        const double n = static_cast<double>(said.back().second.size());
        if (n > 0) {
            end = y + (n - 1) * kAskPitch + caps(kAskWords);
            y += n * kAskPitch + 3;
        }
    }
    const double buttons_at = end + 22;
    std::vector<std::string> does;
    double under_at = 0.0;
    if (!labels.empty()) {
        std::size_t most = 0;
        lit = std::clamp(lit, 0, static_cast<int>(labels.size()) - 1);
        for (std::size_t j = 0; j < under.size(); ++j) {
            auto lines = lines_in(under[j], kAskUnder);
            most = std::max(most, lines.size());
            if (static_cast<int>(j) == lit)
                does = std::move(lines);
        }
        end = buttons_at + kAskButtonHigh;
        under_at = end + 18;
        if (most > 0)
            end = under_at + static_cast<double>(most - 1) * kAskUnderPitch + caps(kAskUnder);
    }
    const double high = end + 24;

    paint.fill({0.0, 0.0, W, H}, {0.0f, 0.0f, 0.0f, 0.55f}, 0.0f);
    const double x0 = std::round((W - kAskWide * s) / 2.0), y0 = std::round((H - high * s) / 2.0);
    const auto box = [&](double x, double top, double w, double h) { return Box{x0 + x * s, y0 + top * s, w * s, h * s}; };
    const auto words = [&](double x, double cap_top, const std::string& t, double size, int32_t weight, Rgba c) {
        paint.text(x0 + x * s, y0 + (cap_top - 0.285 * size) * s, t, px(size), weight, c);
    };
    const auto width_of = [&](const std::string& t, double size, int32_t weight) {
        float w = 0.0f, h = 0.0f;
        paint.measure(t, px(size), weight, w, h);
        return static_cast<double>(w) / s;
    };
    const float line = static_cast<float>(std::max(1.0, 1.5 * s));
    L.window = box(0, 0, kAskWide, high);
    const float round = lk.start ? 0.0f : px(8);   // the start menu's: square
    paint.fill(L.window, lk.sheet, round);
    paint.outline(L.window, alpha(lk.accent, lk.start ? 0.6f : 0.5f), round, line);
    words(kAskPad, title_at, title, kAskTitle, VISE_TEXT_WEIGHT_BOLD, lk.text);
    paint.fill(box(kAskPad, rule_at, 150, 1.5), lk.accent, 0.0f);
    fade_box(paint, box(kAskPad + 150, rule_at, 250, 1.5), lk.accent, alpha(lk.accent, 0.0f));
    for (std::size_t i = 0; i < body.size(); ++i) {
        for (std::size_t k = 0; k < said[i].second.size(); ++k)
            words(kAskPad, said[i].first + static_cast<double>(k) * kAskPitch, said[i].second[k], kAskWords, body[i].weight,
                  body[i].colour);
    }
    for (std::size_t j = 0; j < labels.size(); ++j) {
        const double x = kAskPad + static_cast<double>(j) * (kAskButton + kAskGap);
        const bool on = static_cast<int>(j) == lit;
        const Box b = box(x, buttons_at, kAskButton, kAskButtonHigh);
        const float corner = lk.start ? 0.0f : px(5);
        if (on)
            lit_box(paint, b, s, corner);
        else
            paint.outline(b, alpha(lk.text, 0.7f), corner, line);
        const double lw = width_of(labels[j], kAskLabel, VISE_TEXT_WEIGHT_SEMIBOLD);
        words(x + (kAskButton - lw) / 2, buttons_at + (kAskButtonHigh - caps(kAskLabel)) / 2, labels[j], kAskLabel,
              VISE_TEXT_WEIGHT_SEMIBOLD, on ? lk.lit : lk.text);
        L.buttons.push_back(b);
    }
    for (std::size_t k = 0; k < does.size(); ++k)
        words(kAskPad, under_at + static_cast<double>(k) * kAskUnderPitch, does[k], kAskUnder,
              under[static_cast<std::size_t>(lit)].weight, under[static_cast<std::size_t>(lit)].colour);
    return L;
}

// A list's scrollbar, drawn when the list doesn't all fit (track w 0: none).
struct ScrollBar {
    Box track;                       // the thin rail beside the list
    Box thumb;                       // the part of it that stands for the rows shown
    Box grab;                        // where the mouse takes it: the rail, wider
    int from = 0;                    // the list's first row (a mod's own page: its tab's; 3.10.0)
    int first = 0;                   // the rows shown: `room` of them from `first` of them on, of `count`
    int room = 0;
    int count = 0;
};

// The info panel's tabs under a mod's name: its info, its settings.
constexpr char kInfoTab[] = "INFO";
constexpr char kSettingsTab[] = "SETTINGS";

// Where the page's parts went: the mouse finds what it points at by them
// (the tests too).
struct PageLayout {
    double scale = 1.0;
    Box frame;                       // the 16:9 frame the page is laid out in
    Box list;                        // the mod list's rows
    Box panel;                       // the right-hand panel
    std::vector<Box> mod_rows;       // the list's rows shown: mods from mod_first on
    int mod_first = 0;
    std::vector<Box> switches;       // their switches
    Box link;                        // the highlighted mod's GitHub page (w 0: none)
    Box info_tab;                    // the highlighted mod's Info tab, under its name (w 0: none)
    Box settings_tab;                // its Settings tab, right of it (w 0: none)
    std::vector<std::pair<Box, int>> parts;   // a mod's own page: its tabs, each with its number (3.10.0)
    Box notice;                      // whether a restart is needed
    Box window;                      // a mod's settings in the panel (their rows, scrollbar and buttons), or the
                                     // question on the way out (w 0: none)
    std::vector<Box> rows;           // the settings' rows shown: rows from row_first on
    int row_first = 0;
    std::vector<Box> buttons;        // the settings' Ok and Cancel, or the question's three
    Box hints;                       // the button hints, all of them
    std::vector<std::pair<Box, int>> hint_boxes;   // each hint, and the Act it stands for (-1: none)
    Box info;                        // the status / description lines
    ScrollBar mod_bar;               // the mod list's scrollbar, right of it
    ScrollBar row_bar;               // the settings', right of them
};

// The mods folder as the page names it: %LOCALAPPDATA%\... when it is there
// (shorter, and no user name on the screen).
std::string folder_words(const std::wstring& folder)
{
    std::wstring where = folder.empty() ? std::wstring(L"the mods folder") : folder;
    const std::wstring local = env_var(L"LOCALAPPDATA");
    if (!local.empty() && where.size() > local.size() && lower(where.substr(0, local.size())) == lower(local))
        where = L"%LOCALAPPDATA%" + where.substr(local.size());
    return utf8(where);
}

const char* kind_words(int kind)
{
    switch (kind) {
    case kVisePlugin: return "VISE plugin";
    case kViseScript: return "VISE script";
    case kOwnProgram: return "Its own program";
    default: return "VODKA mod";
    }
}

// "v1.5.2" (a version that starts with a letter as it is).
std::string version_words(const std::string& version)
{
    if (version.empty())
        return {};
    return digit(version[0]) ? "v" + version : version;
}

// Whether it runs, as the info panel says it (`start`: opened from the start
// menu, before the game has loaded).
std::string status_words(const ModRow& m, bool start = false)
{
    if (m.mend)
        return std::string(m.want_on ? "On" : "Off") + " once saved, all of it";
    if (m.files.empty() || m.want_on == m.on)
        return m.state;
    if (!m.watched && m.running == m.want_on)
        return m.want_on ? "On once saved: the game still runs it" : "Off once saved: the game isn't running it now";
    return std::string(m.want_on ? "On once saved: it starts " : "Off once saved: it stops ") +
           (m.watched ? when_it_goes_on(start) : "when the game restarts");
}

// The short word at the right of a mod's row, by its switch: it is on and
// doesn't run, or it is off and still runs. Empty: none. In the switch's place
// for a mod that runs on its own (3.8.0).
std::string tag_of(const ModRow& m)
{
    if (m.kind == kOwnProgram && m.running)
        return "Runs on its own";
    if (m.files.empty())
        return "Not found";
    if (m.on && m.want_on && !m.running)
        return m.turned ? "After restart" : "Not running";
    if (!m.on && !m.want_on && m.running)
        return "Until restart";
    if (m.want_on == m.on && !m.mend && !odd_file(m).empty())
        return m.on ? "Partly off" : "Partly on";
    return {};
}

// What the info lines say of the highlighted mod in the list.
std::string mod_words(const ModRow& m)
{
    std::string text = has_rows(m) ? std::string("Enter or a click opens its settings.") : m.problem;
    if (has_rows(m) && !m.note.empty())
        text += " " + m.note;
    if (const std::string odd = m.want_on == m.on && !m.mend ? odd_file(m) : std::string(); !odd.empty())
        text += " " + odd + (m.on ? " is off: turn the mod off and on again here, and all of it is on."
                                  : " is on: turn the mod on and off again here, and all of it is off.");
    if (!m.why.empty())
        text += " VISE's log: " + m.why + ".";
    return text;
}

// What the info lines say of a row of the settings window.
std::string row_words(const ModRow& m, const Row& r)
{
    switch (r.kind) {
    case Row::kKey: {
        std::string text = r.about.empty() ? r.label + "." : sentence(r.about);
        if (r.declared && r.default_vk)
            text += " Default: " + r.default_cap + ".";
        return text;
    }
    case Row::kChoice:
        if (!r.about.empty())
            return r.about;
        if (is_toggle(r))
            return r.label + ": on or off.";
        {
            std::string list;
            for (std::size_t i = 0; i < r.choices.size(); ++i)
                list += (i ? ", " : "") + utf8(r.choices[i]);
            return r.label + ": " + list + ".";
        }
    case Row::kNumber: return r.about.empty() ? r.label + "." : r.about;
    case Row::kText:
        return (r.about.empty() ? std::string() : sentence(r.about) + " ") + "The page can't type text: change it in " +
               utf8(leaf(m.file)) + ".";
    case Row::kDefaults: return "Gives every key of " + m.name + " its default.";
    case Row::kUndo:
        return "Puts " + utf8(leaf(m.file)) + " back as it was before the Mods page first changed it, this time the "
               "game runs.";
    case Row::kInfo:
    case Row::kAction: return r.about.empty() ? r.label + "." : r.about;
    default: return {};
    }
}

// What a mod's own page says of the highlighted setting, under its name (3.10.0).
std::string own_words(const ModRow& m, const Row& r)
{
    switch (r.kind) {
    case Row::kKey: return r.about.empty() ? std::string() : sentence(r.about);
    case Row::kDefaults: return "Gives all keys, in every tab, their defaults.";
    case Row::kUndo:
        return "Puts everything here back as it was before the first change, this time the game runs.";
    default: return sentence(row_words(m, r));
    }
}

// At that page's foot: nothing has to be saved there. And when a change of the
// highlighted setting takes effect, if that isn't at once.
std::string saves_words(const Row* r)
{
    const std::string saved = "Changes are saved automatically.";
    if (!r || r->takes == Takes::kAtOnce || r->kind == Row::kDefaults || r->kind == Row::kUndo ||
        r->kind == Row::kInfo || r->kind == Row::kText)
        return saved;
    return saved + (r->takes == Takes::kAtStart    ? " This one takes effect the next time the game starts."
                    : r->takes == Takes::kOnResume ? " This one takes effect when the game goes on."
                                                   : " A game restart may be required for this one.");
}

// What the buttons of the question on the way out do (`start`: from the start
// menu, 3.4.0: the game hasn't loaded yet). Ok says when the changes take
// effect, when that is one moment for them all (3.7.2).
std::string leave_words(int button, bool start, const Waits& waits)
{
    const std::string back = start ? "goes back to the start menu." : "goes back to the pause menu.";
    switch (button) {
    case kLeaveOk: {
        const bool restart = waits.restart && !waits.maybe && !waits.game && !waits.mod && !waits.own;
        const bool game = waits.game && !waits.restart && !waits.maybe && !waits.mod && !waits.own;
        return "Saves the changes and " + back +
               (restart ? std::string(" They take effect the next time the game starts.")
                : game  ? std::string(" They take effect ") + when_it_goes_on(start) + "."
                        : std::string());
    }
    case kLeaveRestart:
        return start ? "Saves the changes and starts the game again now, so they take effect."
                     : "Saves the changes and restarts the game now. Anything the game hasn't saved is lost.";
    default: return "Drops all the changes and " + back;
    }
}

// Under the list while nothing is changed (3.7.2: before, "for enabled,
// disabled or edited mods", whatever was changed); then restart_words.
constexpr char kNotice[] = "A game restart is required for most mods turned on or off, and for some settings.";

PageLayout draw_page(const Painter& paint, float W, float H, Page& page, double now)
{
    (void)now;
    PageLayout L;
    const Look& lk = look_of(paint);
    const double s = std::min(W / 1920.0, H / 1080.0);
    const double ox = (W - 1920.0 * s) / 2.0, oy = (H - 1080.0 * s) / 2.0;
    L.scale = s;
    L.frame = {ox, oy, 1920.0 * s, 1080.0 * s};
    const auto X = [&](double v) { return ox + v * s; };
    const auto Y = [&](double v) { return oy + v * s; };
    const auto px = [&](double v) { return static_cast<float>(v * s); };
    const auto box = [&](double x, double y, double w, double h) { return Box{X(x), Y(y), w * s, h * s}; };
    const double hair = std::max(1.0, std::round(s));   // a line one pixel thick at 1080p
    const auto width_of = [&](const std::string& t, double size, int32_t weight) {
        float w = 0.0f, h = 0.0f;
        paint.measure(t, px(size), weight, w, h);
        return static_cast<double>(w) / s;   // in page units
    };
    // Text placed by the top of its capitals (Segoe UI: they are 0.526 of
    // the size, their top 0.285 of it below the text's top); x in page units.
    const auto words = [&](double x, double cap_top, const std::string& t, double size, int32_t weight, Rgba c) {
        paint.text(X(x), Y(cap_top - 0.285 * size), t, px(size), weight, c);
    };
    // One line of at most `width` page units (cut with an ellipsis).
    const auto one_line = [&](const std::string& t, double size, int32_t weight, double width) {
        const auto lines = wrap(paint, t, px(size), weight, std::max(1.0, width) * s, 1);
        return lines.empty() ? std::string() : lines[0];
    };
    // Lines of at most `width` page units, `pitch` apart: where the next
    // would go.
    const auto lines_of = [&](double x, double cap_top, const std::string& t, double size, int32_t weight,
                              double width, int max_lines, double pitch, Rgba c) {
        const auto lines = wrap(paint, t, px(size), weight, width * s, max_lines);
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(x, cap_top + pitch * static_cast<double>(i), lines[i], size, weight, c);
        return cap_top + pitch * static_cast<double>(lines.size());
    };
    const auto caps_of = [](const std::string& t) { return utf8(upper(from_utf8(t))); };
    // The pink rule under a title: solid, then fading out.
    const auto rule = [&](double x, double y, double solid, double fade) {
        paint.fill(box(x, y, solid, 2), lk.accent, 0.0f);
        const int steps = 32;
        for (int i = 0; i < steps; ++i) {
            const double a = 1.0 - (i + 0.5) / steps;
            paint.fill({X(x + solid + fade * i / steps), Y(y), fade / steps * s + 0.5, 2 * s},
                       alpha(lk.accent, static_cast<float>(a)), 0.0f);
        }
    };
    // A button: white with ink words while it has the highlight, outlined
    // otherwise.
    const auto button = [&](double x, double y, double w, double h, const std::string& label, bool lit) {
        const Box b = box(x, y, w, h);
        const float round = lk.start ? 0.0f : static_cast<float>(6 * s);   // the start menu's: square
        if (lit)
            lit_box(paint, b, s, round);
        else
            paint.outline(b, alpha(lk.text, 0.7f), round, static_cast<float>(std::max(1.0, 1.5 * s)));
        const double lw = width_of(label, 30, VISE_TEXT_WEIGHT_SEMIBOLD);
        words(x + (w - lw) / 2, y + (h - 0.526 * 30) / 2, label, 30, VISE_TEXT_WEIGHT_SEMIBOLD, lit ? lk.lit : lk.text);
        return b;
    };
    // A list's scrollbar, when the list doesn't all fit: a thin rounded rail
    // centered on `cx`, from `top`, `h` high, its thumb as long as the part
    // shown. Under the mouse it widens and lights up; held, it turns pink.
    // `front`: the list in front (the mouse can have it).
    const auto scrollbar = [&](int which, bool front, double cx, double top, double h, int first, int room,
                               int count) {
        ScrollBar b;
        b.first = first;
        b.room = room;
        b.count = count;
        if (room <= 0 || count <= room)
            return b;
        const bool held = front && page.drag == which, hot = held || (front && page.bar_hover == which);
        const double w = hot ? 10 : 6;
        const double th = std::min(h, std::max(56.0, h * room / count));
        const double ty = top + (h - th) * std::clamp(first, 0, count - room) / (count - room);
        b.track = box(cx - w / 2, top, w, h);
        b.thumb = box(cx - w / 2, ty, w, th);
        b.grab = box(cx - 18, top, 36, h);
        paint.fill(b.track, alpha(lk.text, hot ? 0.16f : 0.1f), static_cast<float>(w / 2 * s));
        paint.fill(b.thumb, held ? lk.accent : alpha(lk.text, hot ? 0.85f : 0.5f), static_cast<float>(w / 2 * s));
        return b;
    };

    // A tab: the one shown white with dark words, the others outlined (brighter
    // under the mouse), dim where a click opens nothing. As wide as its words and
    // `pad` at either side, `least` at least.
    const auto tab = [&](double x, double y, double h, double size, double pad, double least, const std::string& label,
                         bool shown, bool open, bool hover) {
        const double lw = width_of(label, size, VISE_TEXT_WEIGHT_BOLD);
        const double w = std::max(least, lw + 2 * pad);
        const Box b = box(x, y, w, h);
        if (shown) {
            lit_box(paint, b, s, 0.0f);
        } else {
            const bool lit = open && hover;
            paint.fill(b, alpha(lk.text, !open ? 0.05f : lit ? 0.26f : 0.12f), 0.0f);
            paint.outline(b, alpha(lk.text, !open ? 0.15f : lit ? 0.8f : 0.4f), 0.0f, static_cast<float>(hair));
        }
        words(x + (w - lw) / 2, y + (h - 0.526 * size) / 2, label, size, VISE_TEXT_WEIGHT_BOLD,
              shown ? lk.lit : open ? lk.text : alpha(lk.text, 0.35f));
        return b;
    };
    // A mod's settings as rows, those of `shown_span`: the one highlighted white
    // with its value at the right, a scrollbar right of them (centered on
    // `bar_x`) when they don't all fit. In the info panel, and on a page of
    // their own (3.10.0), where they are bigger.
    struct RowsAt {
        double x0, x1, top, pitch, bar;   // their edges, the first one's top, how far apart they are, how high
        int room;                         // how many there is room for
        double words_in, value_in, key_in;   // how far from the edges: the words, a value, a key's box
        double size, cap, value, value_cap, key, key_cap, key_box;   // each one's size and capitals' height; the box's
        double bar_x;
    };
    const auto setting_rows = [&](const ModRow& m, const RowsAt& at) {
        const Span span = shown_span(page, m);
        const int rows = span.to - span.from;
        const double iw = at.x1 - at.x0;
        if (rows > 0) {
            page.row = std::clamp(page.row, span.from, span.to - 1);
            const bool moved = page.row != page.row_fit;   // by the keys: the mouse picks rows in sight
            if (page.row < page.row_top)
                page.row_top = page.row;
            if (page.row >= page.row_top + at.room)
                page.row_top = page.row - at.room + 1;
            // A heading right above the highlight shows with it.
            if (moved && page.row_top == page.row && page.row > span.from &&
                m.rows[static_cast<std::size_t>(page.row - 1)].kind == Row::kHeading)
                page.row_top = page.row - 1;
            page.row_fit = page.row;
        }
        page.row_top = std::clamp(page.row_top, span.from, std::max(span.from, span.to - at.room));
        L.row_first = page.row_top;
        for (int r = page.row_top; r < std::min(span.to, page.row_top + at.room); ++r) {
            const Row& row = m.rows[static_cast<std::size_t>(r)];
            const double top = at.top + (r - page.row_top) * at.pitch;
            const Box rb = box(at.x0, top, iw, at.bar);
            L.rows.push_back(rb);
            const double cap_top = top + (at.bar - at.cap) / 2;
            if (row.kind == Row::kHeading) {
                words(at.x0 + 2, top + at.bar - 13.2 - 8, one_line(caps_of(row.label), 25, VISE_TEXT_WEIGHT_BOLD, iw - 4),
                      25, VISE_TEXT_WEIGHT_BOLD, lk.accent);
                paint.fill({X(at.x0), Y(top + at.pitch) - hair, iw * s, hair}, alpha(lk.accent, 0.35f), 0.0f);
                continue;
            }
            const bool lit = !page.on_buttons && r == page.row;
            if (lit)
                highlight(paint, rb, 1.0f, s, at.words_in);
            paint.fill({X(at.x0), Y(top + at.pitch) - hair, iw * s, hair}, alpha(lk.text, lk.start ? 0.1f : 0.14f), 0.0f);
            const Rgba c = lit ? lk.lit : lk.dim;
            // The value at the right: a key in a cap (pink while the page
            // waits for a new one), a choice or a number between arrows
            // while highlighted, text dimmed.
            double value_w = 0.0;
            if (row.kind == Row::kKey) {
                const bool waiting = lit && page.capture;
                const std::string label =
                    waiting ? std::string("Press a key")
                            : one_line(shown(row, page.layouts), at.key, VISE_TEXT_WEIGHT_SEMIBOLD, 240);
                const double lw = width_of(label, at.key, VISE_TEXT_WEIGHT_SEMIBOLD);
                const double cw = std::max(at.key_box + 4, lw + 26), ch = at.key_box;
                const Box cap = box(at.x1 - at.key_in - cw, top + (at.bar - ch) / 2, cw, ch);
                // (The start menu's look: a light cap on its plum too.)
                const Rgba fill = waiting              ? lk.accent
                                  : lit && !lk.start   ? kInk
                                                       : alpha(lk.text, row.vk ? 0.92f : 0.35f);
                const Rgba ink = waiting || lk.start ? lk.ink : lit ? lk.text : kInk;
                paint.fill(cap, fill, static_cast<float>(5 * s));
                words(at.x1 - at.key_in - cw + (cw - lw) / 2, top + (at.bar - at.key_cap) / 2, label, at.key,
                      VISE_TEXT_WEIGHT_SEMIBOLD, ink);
                value_w = cw + at.key_in;
            } else if (row.kind == Row::kChoice || row.kind == Row::kNumber || row.kind == Row::kText ||
                       (row.kind == Row::kInfo && !trim(row.text).empty())) {
                // A numbered choice with what its number means ("1 · clothes").
                std::string full = shown(row, page.layouts);
                if (row.kind == Row::kChoice && !is_toggle(row) && is_number(trim(row.text))) {
                    if (const std::wstring meaning = meaning_of(row.notes, row.text); !meaning.empty())
                        full += "  \xC2\xB7  " + utf8(meaning);
                }
                const std::string v = one_line(full, at.value, VISE_TEXT_WEIGHT_REGULAR, 300);
                const bool arrows = lit && (row.kind == Row::kChoice || row.kind == Row::kNumber);
                const std::string t = arrows ? "\xE2\x80\xB9   " + v + "   \xE2\x80\xBA" : v;
                const double tw = width_of(t, at.value, VISE_TEXT_WEIGHT_REGULAR);
                const Rgba vc = row.kind == Row::kText   ? alpha(c, 0.5f)
                                : row.kind == Row::kInfo ? alpha(c, 0.75f)
                                : lit                    ? lk.lit
                                                         : alpha(lk.dim, 0.85f);
                words(at.x1 - at.value_in - tw, top + (at.bar - at.value_cap) / 2, t, at.value, VISE_TEXT_WEIGHT_REGULAR,
                      vc);
                value_w = tw + at.value_in;
            }
            words(at.x0 + at.words_in, cap_top,
                  one_line(row.label, at.size, VISE_TEXT_WEIGHT_REGULAR, iw - at.words_in - value_w - 24), at.size,
                  VISE_TEXT_WEIGHT_REGULAR, c);
        }
        L.row_bar = scrollbar(kRowBar, true, at.bar_x, at.top, at.room * at.pitch - (at.pitch - at.bar),
                              page.row_top - span.from, at.room, rows);
        L.row_bar.from = span.from;
    };

    // The backdrop, over the whole screen: the pause menu is not seen. The
    // game's palms at its foot, from the right edge (where the game has them
    // on a wider screen too).
    const Box screen{0.0, 0.0, W, H};
    // (The start menu's look: its picture shows through.)
    if ((!paint.backdrop || !paint.backdrop(screen)) && !lk.start)
        paint.fill(screen, {88 / 255.0f, 56 / 255.0f, 97 / 255.0f, 1.0f}, 0.0f);
    if (paint.palms && kPalmW > 0)
        paint.palms({W - (1920.0 - kPalmX) * s, oy + kPalmY * s, kPalmScale * kPalmW * s, kPalmScale * kPalmH * s});

    // The game's Settings page (VISE's ui_kit_look.luau, in 1080-high units):
    // the title; the list from 143 to 830, its heading in a block 94 high,
    // rows 68.5 apart with a line under each, "2 / 9" under it when it
    // scrolls; the highlighted mod's details from 1158, its title level with
    // the heading, a pink rule under it; the button hints at the foot.
    // (3.5.0, the start menu's look: the title on the picture; the list and
    // the details each in a dark box from 158 to 812, 17 in from the page's
    // sides; under them boxes 62 high, 16 apart, as wide as the boxes above;
    // the words 34 in from a box's left edge.)
    const double foot_top = 828;   // the notice's and the info's place (the start menu's look)
    if (lk.start) {
        dark_box(paint, box(17, 158, 1042 - 17, 812 - 158), hair, s);
        dark_box(paint, box(1124, 158, 1904 - 1124, 812 - 158), hair, s);
    }
    words(lk.start ? 51 : 34, lk.start ? 35 : 33, page.alone ? page.title : std::string(kTitle), 49,
          VISE_TEXT_WEIGHT_BOLD, lk.text);

    const double list_x0 = 33, list_x1 = 996, text_x = 64;   // the list's edges, and its words
    const int mod_count = static_cast<int>(page.mods.size());
    // The details at the right: a mod's, or on a mod's own page a setting's.
    const double p0 = 1158, pw = 716, p1 = p0 + pw;
    // The status lines' capitals. (The start menu's look: in a box under the
    // details, at most 3 lines, clear of the hints.)
    const double info_top = lk.start ? foot_top + (62 - 0.526 * 28) / 2 : 852, info_pitch = 37;
    const int info_lines = !lk.start ? 4 : 3;
    L.panel = box(p0, 160, pw, info_top + info_lines * info_pitch - 160);
    std::string info_text;
    Tone info_tone = kPlain;
    if (page.alone && mod_count > 0) {
        // A mod's settings by themselves (3.10.0), laid out as the game's own
        // Settings page: their headings as tabs under the title, between the
        // keys that change them; the settings at the left, the highlighted
        // one's name and what it does at the right.
        const ModRow& m = page.mods[0];
        const std::vector<Part> parts = parts_of(m);
        const std::size_t here = static_cast<std::size_t>(part_at(parts, page.row));
        const double strip_x0 = 34, strip_x1 = 1886, strip_y = 77, strip_h = 36;
        if (parts.size() > 1) {
            // The two keys, light as the game has them there (a click on one
            // changes the tab as well).
            const double key_h = 30, key_size = 22, key_gap = 14;
            const auto key_width = [&](const std::string& name) {
                return std::max(key_h, width_of(name, key_size, VISE_TEXT_WEIGHT_SEMIBOLD) + 16);
            };
            const auto key = [&](double x, const std::string& name, Act act) {
                const double w = key_width(name), lw = width_of(name, key_size, VISE_TEXT_WEIGHT_SEMIBOLD);
                const Box b = box(x, strip_y + (strip_h - key_h) / 2, w, key_h);
                paint.fill(b, alpha(lk.text, 0.92f), static_cast<float>(5 * s));
                words(x + (w - lw) / 2, strip_y + (strip_h - 0.526 * key_size) / 2, name, key_size,
                      VISE_TEXT_WEIGHT_SEMIBOLD, kInk);
                L.hint_boxes.push_back({b, act});
            };
            const double left = strip_x0 + key_width(page.tab_keys[0]) + key_gap;
            const double right = strip_x1 - key_width(page.tab_keys[1]) - key_gap;
            // The tabs, smaller where they don't all fit; if they still don't,
            // without the first ones until the one shown is there.
            const double gap = 6;
            double size = 24, pad = 22;
            const auto length = [&](std::size_t from, std::size_t to) {
                double w = 0.0;
                for (std::size_t i = from; i <= to; ++i)
                    w += width_of(caps_of(parts[i].name), size, VISE_TEXT_WEIGHT_BOLD) + 2 * pad + (i > from ? gap : 0.0);
                return w;
            };
            while (size > 18 && length(0, parts.size() - 1) > right - left) {
                size -= 1;
                pad = std::max(10.0, pad - 2);
            }
            std::size_t first = 0;
            while (first < here && length(first, here) > right - left)
                ++first;
            double x = left;
            for (std::size_t i = first; i < parts.size() && (i == first || x + length(i, i) <= right + 0.5); ++i) {
                const Box b = tab(x, strip_y, strip_h, size, pad, 0.0, caps_of(parts[i].name), i == here, true,
                                  page.part_hover == static_cast<int>(i));
                L.parts.push_back({b, static_cast<int>(i)});
                x += b.w / s + gap;
            }
            key(strip_x0, page.tab_keys[0], kPartUp);
            key(x - gap + key_gap, page.tab_keys[1], kPartDown);
        } else if (!parts.empty() && heading_of(m, parts[0].row) >= 0) {
            words(strip_x0, strip_y + (strip_h - 0.526 * 28) / 2, caps_of(parts[0].name), 28, VISE_TEXT_WEIGHT_BOLD,
                  lk.accent);
        }
        const double rows_y = 150, kp = 56, kbar = 54.6;
        const int room = 13;
        setting_rows(m, {list_x0, list_x1, rows_y, kp, kbar, room, text_x - list_x0, 24, 20, 32, 16.8, 30, 15.8, 26, 13.7,
                         39, list_x1 + 24});
        L.window = box(list_x0, rows_y, list_x1 + 42 - list_x0, room * kp);
        const Row* r = nullptr;
        if (page.row >= 0 && page.row < static_cast<int>(m.rows.size()) &&
            selectable(m.rows[static_cast<std::size_t>(page.row)]))
            r = &m.rows[static_cast<std::size_t>(page.row)];
        if (r) {
            const std::string name = caps_of(r->label);
            double size = 47;   // (a long name smaller, then cut)
            while (size > 32 && width_of(name, size, VISE_TEXT_WEIGHT_BOLD) > pw)
                size -= 1;
            words(p0, 162 + 0.526 * (47 - size), one_line(name, size, VISE_TEXT_WEIGHT_BOLD, pw), size,
                  VISE_TEXT_WEIGHT_BOLD, lk.text);
            rule(p0, 204.6, 235.5, 501);
            const double y = lines_of(p0, 240, own_words(m, *r), 33.5, VISE_TEXT_WEIGHT_REGULAR, pw - 40, 6, 38.4,
                                      alpha(lk.text, 0.9f)) + 22;
            if (r->kind == Row::kKey && r->declared && r->default_vk) {
                words(p0, y + 0.526 * (28 - 23), "DEFAULT", 23, VISE_TEXT_WEIGHT_BOLD, alpha(lk.text, 0.55f));
                words(p0 + 140, y, one_line(r->default_cap, 28, VISE_TEXT_WEIGHT_REGULAR, pw - 140), 28,
                      VISE_TEXT_WEIGHT_REGULAR, alpha(lk.text, 0.92f));
            }
        }
        info_text = page.status;
        info_tone = page.tone;
        paint.fill(box(36, 920, 4, 30), lk.accent, 0.0f);
        words(51, 926, one_line(saves_words(r), 26, VISE_TEXT_WEIGHT_REGULAR, list_x1 - 51), 26, VISE_TEXT_WEIGHT_REGULAR,
              alpha(lk.text, 0.8f));
    } else {
        const double head_top = 143, rows_top = head_top + 94.4, pitch = 68.5, bar_h = 67.4, rows_bottom = 830;
        words(51, 194, "INSTALLED MODS", 47, VISE_TEXT_WEIGHT_BOLD, lk.text);
        if (mod_count > 0) {
            // How many are on and off, and how many changed, at the heading's right.
            // (A mod that runs on its own is neither on nor off here.)
            int on = 0, off = 0, edited = 0;
            for (const ModRow& m : page.mods) {
                if (m.kind != kOwnProgram)
                    ++(m.want_on ? on : off);
                edited += changed(m) ? 1 : 0;
            }
            const std::string counts = std::to_string(on) + " on  \xC2\xB7  " + std::to_string(off) + " off";
            const std::string more = edited ? "  \xC2\xB7  " + std::to_string(edited) + " changed" : std::string();
            const double cw = width_of(counts, 28, VISE_TEXT_WEIGHT_REGULAR);
            const double mw = more.empty() ? 0.0 : width_of(more, 28, VISE_TEXT_WEIGHT_REGULAR);
            const double cap = 194 + 0.526 * (47 - 28);   // on the heading's baseline
            words(list_x1 - 24 - mw - cw, cap, counts, 28, VISE_TEXT_WEIGHT_REGULAR, alpha(lk.text, 0.7f));
            if (!more.empty())
                words(list_x1 - 24 - mw, cap, more, 28, VISE_TEXT_WEIGHT_REGULAR, lk.accent);
        }
        const int mod_room = std::max(1, static_cast<int>((rows_bottom - rows_top) / pitch));
        page.mod = wrap_index(page.mod, std::max(mod_count, 1));
        if (page.mod < page.mod_top)
            page.mod_top = page.mod;
        if (page.mod >= page.mod_top + mod_room)
            page.mod_top = page.mod - mod_room + 1;
        page.mod_top = std::clamp(page.mod_top, 0, std::max(0, mod_count - mod_room));
        L.list = box(list_x0, rows_top, list_x1 - list_x0, mod_room * pitch);
        L.mod_first = page.mod_top;
        if (mod_count == 0)
            words(text_x, rows_top + (pitch - 17.6) / 2, "No mods were found.", 33.5, VISE_TEXT_WEIGHT_REGULAR,
                  alpha(lk.text, 0.6f));
        for (int i = page.mod_top; i < std::min(mod_count, page.mod_top + mod_room); ++i) {
            const ModRow& m = page.mods[static_cast<std::size_t>(i)];
            const double top = rows_top + (i - page.mod_top) * pitch;
            const bool here = i == page.mod;
            const bool lit = here && page.mode == kList;   // white while the list has the highlight
            const Box row = box(list_x0, top, list_x1 - list_x0, bar_h);
            L.mod_rows.push_back(row);
            if (here)
                highlight(paint, row, lit ? 1.0f : lk.start ? 0.45f : 0.16f, s);
            // The line under it; pink between the groups (on, then off), as they
            // were when the page opened.
            const bool split = i + 1 < mod_count && page.mods[static_cast<std::size_t>(i + 1)].group != m.group;
            const double line = split ? 2 * hair : hair;
            paint.fill({X(list_x0), Y(top + pitch) - line, (list_x1 - list_x0) * s, line},
                       split ? lk.accent : alpha(lk.text, lk.start ? 0.12f : 0.2f), 0.0f);
            // Its words: dark on the game's white highlight, white on the start
            // menu's plum (its other rows dim).
            const Rgba c = lit ? lk.lit : here ? lk.text : lk.dim;
            // Its switch, at the right end (none for a mod that runs on its own).
            const bool own = m.kind == kOwnProgram;
            const double sw = 72, sh = 36, sx = list_x1 - 24 - sw, sy = top + (bar_h - sh) / 2;
            const Box track = own ? Box{} : box(sx, sy, sw, sh);
            L.switches.push_back(track);
            const double knob = 28, inset = (sh - knob) / 2;
            if (own) {
                // (Its word stands there, below.)
            } else if (m.want_on) {
                paint.fill(track, lk.accent, static_cast<float>(sh / 2 * s));
                paint.fill(box(sx + sw - inset - knob, sy + inset, knob, knob), lk.text,
                           static_cast<float>(knob / 2 * s));
                if (lit)
                    paint.outline(track, alpha(lk.lit, 0.35f), static_cast<float>(sh / 2 * s), static_cast<float>(hair));
            } else {
                paint.fill(track, alpha(c, 0.22f), static_cast<float>(sh / 2 * s));
                paint.fill(box(sx + inset, sy + inset, knob, knob), alpha(c, 0.85f), static_cast<float>(knob / 2 * s));
            }
            // Left of it: that it doesn't run, or still runs. (In its place, and
            // quiet: that the mod runs on its own.)
            double tag_w = 0.0;
            if (const std::string tag = tag_of(m); !tag.empty()) {
                const bool quiet = own && m.running;
                const int32_t weight = quiet ? VISE_TEXT_WEIGHT_REGULAR : VISE_TEXT_WEIGHT_SEMIBOLD;
                const double end = own ? list_x1 - 24 : sx - 20;
                tag_w = width_of(tag, 26, weight);
                words(end - tag_w, top + (bar_h - 13.7) / 2, tag, 26, weight,
                      quiet ? alpha(c, 0.62f) : lit && !lk.start ? alpha(kInk, 0.8f) : lk.accent);
                tag_w = sx - (end - tag_w);
            }
            // A dot: changed, not saved yet.
            if (changed(m))
                paint.fill(box(41, top + bar_h / 2 - 6, 12, 12), lit && !lk.start ? kInk : lk.accent, static_cast<float>(6 * s));
            // Its name, then its version.
            const std::string version = version_words(m.version);
            const double version_w = version.empty() ? 0.0 : width_of(version, 26, VISE_TEXT_WEIGHT_REGULAR) + 14;
            const double room = sx - 24 - tag_w - text_x;
            const std::string name = one_line(m.name, 33.5, VISE_TEXT_WEIGHT_REGULAR, std::max(80.0, room - version_w));
            const double name_w = width_of(name, 33.5, VISE_TEXT_WEIGHT_REGULAR);
            const double name_cap = top + (pitch - 17.6) / 2;
            words(text_x, name_cap, name, 33.5, VISE_TEXT_WEIGHT_REGULAR, m.want_on ? c : alpha(c, 0.6f));
            if (!version.empty() && text_x + name_w + version_w <= sx - 24 - tag_w + 1)
                words(text_x + name_w + 14, name_cap + 17.6 - 13.7, version, 26, VISE_TEXT_WEIGHT_REGULAR,
                      alpha(c, m.want_on ? 0.62f : 0.45f));
        }
        // Its scrollbar, right of it, when it doesn't all fit.
        L.mod_bar = scrollbar(kModBar, page.mode == kList, list_x1 + 24, rows_top, mod_room * pitch - (pitch - bar_h),
                              page.mod_top, mod_room, mod_count);
        // (No "which of how many" under the list since 3.5.0, in either look: the
        // scrollbar shows it.)
        // Whether a restart is needed, under the list. (The start menu's look: in a
        // box with a coral left edge as wide as the list's.)
        {
            const double pitch_n = 34;
            const auto lines = wrap(paint, any_changes(page) ? restart_words(page) : std::string(kNotice), px(26),
                                    VISE_TEXT_WEIGHT_REGULAR, (list_x1 - 51) * s, 2);
            const double top = lk.start ? foot_top + (62 - 0.526 * 26) / 2 : 926;
            if (lk.start) {
                const double tall = 62 + pitch_n * static_cast<double>(lines.empty() ? 0 : lines.size() - 1);
                const Box d = dark_box(paint, box(17, foot_top, 1042 - 17, tall), hair, s, false);
                paint.fill({d.x, d.y, std::max(1.0, std::round(4 * s)), d.h}, lk.accent, 0.0f);
                L.notice = d;
            } else {
                paint.fill(box(36, top - 6, 4, pitch_n * static_cast<double>(lines.size()) - 4), lk.accent, 0.0f);
                L.notice = box(36, top - 6, list_x1 - 36, pitch_n * static_cast<double>(lines.size()));
            }
            for (std::size_t i = 0; i < lines.size(); ++i)
                words(51, top + pitch_n * static_cast<double>(i), lines[i], 26, VISE_TEXT_WEIGHT_REGULAR,
                      alpha(lk.text, 0.8f));
        }

        // The highlighted mod: its name and a pink rule, its tabs (Info and
        // Settings), under them its info (what it is, the facts, its GitHub page
        // last) or its settings; then what A does or what was just done.
        if (mod_count == 0) {
            words(p0, 194, kTitle, 47, VISE_TEXT_WEIGHT_BOLD, lk.text);
            rule(p0, 236.6, 235.5, 501);
            lines_of(p0, 271.8, "Mods are looked for in " + folder_words(page.root) +
                                    ", in the mods folder beside vodka.exe, and in VISE's plugins and scripts folders.",
                     33.5, VISE_TEXT_WEIGHT_REGULAR, pw - 40, 6, 38.4, alpha(lk.text, 0.9f));
            info_text = page.status;
            info_tone = page.tone;
        } else {
            const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
            words(p0, 194, one_line(caps_of(m.name), 47, VISE_TEXT_WEIGHT_BOLD, pw), 47, VISE_TEXT_WEIGHT_BOLD, lk.text);
            rule(p0, 236.6, 235.5, 501);
            // Its tabs under its name, as the game's Settings tabs look: the one
            // shown white with dark words, the other outlined (brighter under the
            // mouse: a click shows it). Settings is greyed out for a mod without
            // settings.
            const bool settings = page.mode == kWindow;
            {
                const double tab_y = 258, tab_h = 40, tab_size = 24, tab_gap = 8, tab_pad = 22, tab_least = 130;
                L.info_tab = tab(p0, tab_y, tab_h, tab_size, tab_pad, tab_least, kInfoTab, !settings, true,
                                 page.tab_hover == kTabInfo);
                L.settings_tab = tab(p0 + L.info_tab.w / s + tab_gap, tab_y, tab_h, tab_size, tab_pad, tab_least,
                                     kSettingsTab, settings, has_rows(m), page.tab_hover == kTabSettings);
            }
            if (!settings) {
                double y = 271.8 + 60;
                if (!m.about.empty())
                    y = lines_of(p0, y, m.about, 33.5, VISE_TEXT_WEIGHT_REGULAR, pw - 40, 3, 38.4, alpha(lk.text, 0.9f));
                y += 22;
                const double value_x = p0 + 190, fact_pitch = 46;
                const auto fact = [&](const char* label, const std::string& value, Rgba c) {
                    words(p0, y + 0.526 * (28 - 23), label, 23, VISE_TEXT_WEIGHT_BOLD, alpha(lk.text, 0.55f));
                    const std::string v = one_line(value, 28, VISE_TEXT_WEIGHT_REGULAR, p1 - value_x);
                    words(value_x, y, v, 28, VISE_TEXT_WEIGHT_REGULAR, c);
                    const double top = y;
                    y += fact_pitch;
                    return std::make_pair(top, width_of(v, 28, VISE_TEXT_WEIGHT_REGULAR));
                };
                const Rgba plain = alpha(lk.text, 0.92f), faint = alpha(lk.text, 0.5f);
                fact("VERSION", m.version.empty() ? "Unknown" : m.version, m.version.empty() ? faint : plain);
                const std::string maker = maker_of(m.link);
                fact("MADE BY", maker.empty() ? "Unknown" : maker, maker.empty() ? faint : plain);
                fact("TYPE", kind_words(m.kind), plain);
                const bool trouble =
                    m.kind == kOwnProgram ? !m.running
                                          : (m.want_on && m.on && !m.running) || m.files.empty() ||
                                                (m.want_on == m.on && !m.mend && !odd_file(m).empty());
                fact("STATUS", status_words(m, page.start), trouble ? lk.accent : plain);
                fact("SETTINGS FILE", m.file.empty() ? std::string("None") : utf8(leaf(m.file)), m.file.empty() ? faint : plain);
                if (!m.needs.empty()) {
                    const ModRow* need = mod_named(page, m.needs);
                    const bool missing = m.want_on && (!need || !need->want_on);
                    fact("NEEDS", m.needs + (!need ? " (not installed)" : !need->want_on ? " (off)" : ""),
                         missing ? lk.accent : plain);
                }
                if (m.link.empty()) {
                    fact("GITHUB", "Unknown", faint);
                } else {
                    const auto [top, w] = fact("GITHUB", m.link, lk.accent);
                    paint.fill(box(value_x, top + 14.7 + 5, w, 2), alpha(lk.accent, 0.9f), 0.0f);
                    L.link = box(value_x - 6, top - 12, w + 12, 14.7 + 26);
                }
                if (page.mode == kList && !page.status.empty()) {
                    info_text = page.status;
                    info_tone = page.tone;
                } else {
                    info_text = mod_words(m);
                }
            } else {
                // Its settings: the one highlighted white with its value at the
                // right, a scrollbar right of them when they don't all fit, Ok and
                // Cancel under them. The status lines say what the highlight does,
                // or what was just done.
                const double ix0 = p0, ix1 = p1;
                const double kp = 50, kbar = 48, rows_y = 318, rows_end = 718;
                const int rows = static_cast<int>(m.rows.size());
                const int room = std::max(1, static_cast<int>((rows_end - rows_y) / kp));
                // (The start menu's look: the scrollbar a little nearer, inside the details' box.)
                setting_rows(m, {ix0, ix1, rows_y, kp, kbar, room, 16, 14, 10, 30, 15.8, 28, 14.7, 25, 13.2, 36,
                                 ix1 + (lk.start ? 12 : 22)});
                const double bw = 180, bh = 52, by = rows_y + room * kp + 24;
                // (No "which of how many" left of Ok since 3.5.0, in either look:
                // the scrollbar shows it.)
                L.buttons.push_back(button(ix1 - 2 * bw - 20, by, bw, bh, "Ok", page.on_buttons && page.button == 0));
                L.buttons.push_back(button(ix1 - bw, by, bw, bh, "Cancel", page.on_buttons && page.button == 1));
                L.window = box(ix0, rows_y, ix1 + (lk.start ? 30 : 42) - ix0, by + bh - rows_y);
                if (!page.status.empty()) {
                    info_text = page.status;
                    info_tone = page.tone;
                } else if (page.on_buttons) {
                    info_text = page.button == 0 ? "Ok keeps the changes. They're saved when you leave the Mods page."
                                                 : "Cancel drops the changes made since these settings opened.";
                } else if (page.row >= 0 && page.row < rows) {
                    info_text = row_words(m, m.rows[static_cast<std::size_t>(page.row)]);
                }
            }
        }
    }
    if (!info_text.empty()) {
        const Rgba c = info_tone == kWarn ? lk.accent : info_tone == kGood ? lk.text : alpha(lk.text, 0.75f);
        // (The start menu's look: lines as wide as the box's right edge,
        // 17 in from the page's, allows.)
        const double info_w = lk.start ? 1904 - 34 - p0 : pw;
        const auto lines = wrap(paint, info_text, px(28), VISE_TEXT_WEIGHT_SEMIBOLD, info_w * s, info_lines);
        if (lk.start && !lines.empty()) {
            const Box area = box(1124, foot_top, 1904 - 1124, 62 + info_pitch * static_cast<double>(lines.size() - 1));
            L.info = dark_box(paint, area, hair, s);
        } else {
            L.info = box(p0, info_top - 8, pw, static_cast<double>(lines.size()) * info_pitch + 4);
        }
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(p0, info_top + info_pitch * static_cast<double>(i), lines[i], 28, VISE_TEXT_WEIGHT_SEMIBOLD, c);
    }

    // The question on the way out: what changed, Ok, Save & Restart, Cancel (its keys below, with the page's).
    if (page.mode == kLeave) {
        const bool failed = !page.status.empty() && page.tone == kWarn;
        std::vector<AskLine> under;
        for (int j = 0; j < 3; ++j) {
            if (failed)
                under.push_back({page.status, VISE_TEXT_WEIGHT_SEMIBOLD, lk.accent, 3});
            else
                under.push_back({leave_words(j, page.start, waits_of(page)), VISE_TEXT_WEIGHT_REGULAR, alpha(lk.text, 0.75f), 3});
        }
        const Asked asked = draw_question(paint, W, H, "LEAVE MODS?",
                                          {{changes_words(page), VISE_TEXT_WEIGHT_REGULAR, lk.text, 5},
                                           {restart_words(page), VISE_TEXT_WEIGHT_REGULAR, alpha(lk.text, 0.7f), 3}},
                                          {"Ok", "Save & Restart", "Cancel"}, page.button, under);
        L.window = asked.window;
        L.buttons = asked.buttons;
    }

    // The button hints, bottom right: the buttons in an outlined cap, then
    // what they do.
    struct Hint {
        std::string keys, what;
        int act;
    };
    std::vector<Hint> hints;
    const std::string accept = page.accept_key, extra = page.extra_key;
    // In the pause menu, where a mod has the game's keys: Back by the key the game's own hint has for it (3.10.0).
    const bool as_the_game = (page.alone || (page.keeps_keys && !page.start)) && !page.first_back.empty();
    const std::string back = as_the_game ? page.first_back : page.back_key;
    const Hint move{"Up / Down", "Move", -1}, sides{"Left / Right", "Change", -1}, choose{"Left / Right", "Choose", -1};
    if (mod_count == 0) {
        hints = {{back, "Back", kBack}};
    } else if (page.mode == kLeave) {
        hints = {choose, {accept, "Press", kAccept}, {back, "Back", kBack}};
    } else if (page.mode == kWindow) {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        if (page.capture) {
            hints = {{stays_key(page), "Cancel", kBack}};
        } else if (page.on_buttons) {
            hints = {choose, {accept, "Press", kAccept}, {back, "Cancel", kBack}};
        } else {
            const Row::Kind kind = page.row >= 0 && page.row < static_cast<int>(m.rows.size())
                                       ? m.rows[static_cast<std::size_t>(page.row)].kind
                                       : Row::kText;
            hints = {move};
            // (3.9.0: from heading to heading, in a list many times as long as its place.)
            if (!page.alone && L.row_bar.room > 0 && L.row_bar.count >= 4 * L.row_bar.room &&
                std::count_if(m.rows.begin(), m.rows.end(), [](const Row& r) { return r.kind == Row::kHeading; }) > 1)
                hints.push_back({"PgUp / PgDn", "Heading", -1});
            switch (kind) {
            case Row::kKey: {
                const Row& row = m.rows[static_cast<std::size_t>(page.row)];
                hints.push_back({accept, "Change", kAccept});
                if (row.declared && !extra.empty())
                    hints.push_back({extra, "Default", kExtra});
                if (can_clear(row) && !keyless(row))
                    hints.push_back({"Del", "No key", kClear});
                break;
            }
            case Row::kChoice:
            case Row::kNumber: hints.push_back(sides); break;
            case Row::kDefaults: hints.push_back({accept, "Restore", kAccept}); break;
            case Row::kUndo: hints.push_back({accept, "Undo", kAccept}); break;
            case Row::kAction:
                hints.push_back({accept, m.rows[static_cast<std::size_t>(page.row)].hint, kAccept});
                break;
            default: break;
            }
            hints.push_back({back, "Back", kBack});
        }
    } else {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        hints = {move};
        if (has_rows(m))
            hints.push_back({accept, "Settings", kAccept});
        if (!m.files.empty() && !extra.empty())
            hints.push_back({extra, "On / Off", kExtra});
        // (Its GitHub page is a click on its link.)
        hints.push_back({back, "Back", kBack});
    }
    // (3.5.0: none when Start Menu asks for none, Open's flag 2. The start
    // menu's look: as Start Menu's own pages have them, on its picture, no
    // box behind: each key in a box 28 high (at least as wide), darkened 35%
    // inside, its line round(3s)/2 pixels (at least 1); key and word alike,
    // Bahnschrift 15 pixels at 1080 (a size of 20.25 here), in Start Menu's
    // grey; the word 9 after its key, 28 to the next key; the last word
    // ending 40 in from the right, the boxes' middle 40 up from the foot.)
    if (!page.hints)
        return L;
    const bool neat = lk.start;
    const double button_size = neat ? 20.25 : 25, word_size = neat ? 20.25 : 28;
    const int32_t key_weight = neat ? VISE_TEXT_WEIGHT_REGULAR : VISE_TEXT_WEIGHT_SEMIBOLD;
    const double cap_h = neat ? 28 : 37, cap_pad = neat ? 8 : 9, cap_gap = neat ? 9 : 12, gap = neat ? 28 : 34;
    const double mid = 1080 - 40;   // the start menu's keys' middle
    const double cap_top = neat ? mid - cap_h / 2 : 1028 - 11;   // the keys' boxes
    const double word_cap = neat ? mid - 0.526 * word_size / 2 : 1028;
    const double key_cap = neat ? mid - 0.526 * button_size / 2 : 1028;
    const Rgba hint_words = lk.start ? kHintGrey : lk.text, hint_cap_line = lk.start ? kHintGrey : alpha(lk.text, 0.75f);
    // Where each goes, right to left: its box's left edge and width, and its
    // words' right end.
    struct Spot {
        double cap_x, cap_w, end;
    };
    std::vector<Spot> spots(hints.size());
    const double far_right = neat ? 1920 - 40 : 1920 - 34;
    double right = far_right, left = right;
    for (std::size_t k = hints.size(); k-- > 0;) {
        const double ww = width_of(hints[k].what, word_size, VISE_TEXT_WEIGHT_REGULAR);
        const double bw = width_of(hints[k].keys, button_size, key_weight);
        const double cap_w = neat ? std::max(cap_h, bw + 2 * cap_pad) : bw + 18, cap_x = right - ww - cap_gap - cap_w;
        spots[k] = {cap_x, cap_w, right};
        left = cap_x;
        right = cap_x - gap;
    }
    for (std::size_t k = hints.size(); k-- > 0;) {
        const Hint& hint = hints[k];
        const Spot& at = spots[k];
        const double ww = width_of(hint.what, word_size, VISE_TEXT_WEIGHT_REGULAR);
        words(at.end - ww, word_cap, hint.what, word_size, VISE_TEXT_WEIGHT_REGULAR, hint_words);
        if (neat) {
            const double line = static_cast<double>(std::max(1L, std::lround(3 * s) / 2)), r = 4 * s;
            const Box ob = box(at.cap_x, cap_top, at.cap_w, cap_h);
            paint.fill({ob.x + line, ob.y + line, ob.w - 2 * line, ob.h - 2 * line}, {0.0f, 0.0f, 0.0f, 0.35f},
                       static_cast<float>(std::max(0.0, r - line)));
            paint.outline({ob.x + line / 2, ob.y + line / 2, ob.w - line, ob.h - line}, hint_cap_line,
                          static_cast<float>(r - line / 2), static_cast<float>(line));
            const double kw = width_of(hint.keys, button_size, key_weight);
            words(at.cap_x + (at.cap_w - kw) / 2, key_cap, hint.keys, button_size, key_weight, hint_words);
        } else {
            paint.outline(box(at.cap_x, cap_top, at.cap_w, cap_h), hint_cap_line, static_cast<float>(5 * s),
                          static_cast<float>(std::max(1.0, 1.5 * s)));
            words(at.cap_x + cap_pad, key_cap, hint.keys, button_size, key_weight, hint_words);
        }
        L.hint_boxes.insert(L.hint_boxes.begin(),
                            {box(at.cap_x - 6, cap_top - 6, at.end - at.cap_x + 12, cap_h + 12), hint.act});
    }
    L.hints = box(left, cap_top, far_right - left, cap_h);
    return L;
}

// ------------------------------------------------------- the mouse ----

bool hit(const Box& b, double x, double y)
{
    return b.w > 0.0 && b.h > 0.0 && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

// The list in front (the mods, or the window's settings) moved so `top` is
// its first row shown. The highlight stays in sight: on the row under the
// mouse when `point` (the wheel turned over the list), else on the nearest
// row shown. False: the list didn't move (it is at its end, or all fits).
bool scroll_list(Page& page, const PageLayout& L, int top, bool point, double x, double y)
{
    if (page.mods.empty())
        return false;
    if (page.mode == kList) {
        const ScrollBar& b = L.mod_bar;
        if (b.room <= 0 || b.count <= b.room || b.count != static_cast<int>(page.mods.size()))
            return false;
        top = std::clamp(top, 0, b.count - b.room);
        if (top == page.mod_top)
            return false;
        page.mod_top = top;
        int pick = std::clamp(page.mod, top, top + b.room - 1);
        for (std::size_t i = 0; point && i < L.mod_rows.size(); ++i) {
            if (hit(L.mod_rows[i], x, y))
                pick = std::min(top + static_cast<int>(i), b.count - 1);
        }
        if (pick != page.mod) {
            page.mod = pick;
            page.status.clear();
        }
        return true;
    }
    if (page.mode != kWindow)
        return false;
    const ModRow& m = page.mods[static_cast<std::size_t>(wrap_index(page.mod, static_cast<int>(page.mods.size())))];
    const Span span = shown_span(page, m);
    const ScrollBar& b = L.row_bar;
    if (b.room <= 0 || b.count <= b.room || b.count != span.to - span.from)
        return false;
    top = std::clamp(top, span.from, span.to - b.room);
    if (top == page.row_top)
        return false;
    page.row_top = top;
    int pick = -1;
    for (std::size_t i = 0; point && i < L.rows.size(); ++i) {
        const int r = top + static_cast<int>(i);
        if (hit(L.rows[i], x, y) && r < span.to && selectable(m.rows[static_cast<std::size_t>(r)]))
            pick = r;
    }
    if (pick >= 0) {
        page.row = pick;
        page.on_buttons = false;
    } else if (page.row < top || page.row >= top + b.room) {
        // The nearest row shown that can be highlighted.
        const bool above = page.row < top;
        for (int k = 0; k < b.room && pick < 0; ++k) {
            const int r = above ? top + k : top + b.room - 1 - k;
            if (r >= span.from && r < span.to && selectable(m.rows[static_cast<std::size_t>(r)]))
                pick = r;
        }
        if (pick >= 0)
            page.row = pick;
    }
    page.row_fit = page.row;
    return true;
}

// The mouse holds a scrollbar (page.drag) at height y: the list goes with
// it, a row at a time.
void page_drag(Page& page, const PageLayout& L, double y)
{
    const bool mods = page.drag == kModBar && page.mode == kList;
    const bool rows = page.drag == kRowBar && page.mode == kWindow;
    const ScrollBar& b = mods ? L.mod_bar : L.row_bar;
    if ((!mods && !rows) || page.capture || b.track.h <= 0.0 || b.count <= b.room) {
        page.drag = kNoBar;
        return;
    }
    const double span = b.track.h - b.thumb.h;
    const double at = span > 0.0 ? std::clamp((y - page.drag_grab - b.track.y) / span, 0.0, 1.0) : 0.0;
    scroll_list(page, L, b.from + static_cast<int>(std::lround(at * (b.count - b.room))), false, 0.0, 0.0);
}

// The mouse's wheel turned `notches` (away from you: more than 0; up the
// list) with the mouse at x, y (`point` false: not over the page): the list
// in front moves a row a notch, three in a long one (3.9.0: a mod with a hundred
// keys). With a mod's settings shown, the wheel over the mod list beside them
// moves nothing.
void page_wheel(Page& page, const PageLayout& L, int notches, bool point, double x, double y)
{
    if (notches == 0 || page.capture || page.mods.empty() || page.drag != kNoBar)
        return;
    if (page.mode == kWindow && L.row_bar.count > 80)
        notches *= 3;
    if (page.mode == kList)
        scroll_list(page, L, page.mod_top - notches, point, x, y);
    else if (page.mode == kWindow && !(point && hit(L.list, x, y)))
        scroll_list(page, L, page.row_top - notches, point, x, y);
}

// The mouse moved to x, y (the overlay's pixels, as `L` has them): the
// highlight goes to what it points at.
void page_hover(Page& page, const PageLayout& L, double x, double y)
{
    // The scrollbar under it lights up (the one of the list in front).
    page.bar_hover = page.mode == kList && hit(L.mod_bar.grab, x, y)     ? kModBar
                     : page.mode == kWindow && hit(L.row_bar.grab, x, y) ? kRowBar
                                                                         : kNoBar;
    // The tab under it brightens (the one not shown; Settings for a mod with
    // settings).
    page.tab_hover = kNoTab;
    if ((page.mode == kList || page.mode == kWindow) && !page.mods.empty() && !page.capture)
        page.tab_hover = hit(L.info_tab, x, y) ? kTabInfo : hit(L.settings_tab, x, y) ? kTabSettings : kNoTab;
    page.part_hover = -1;   // (a mod's own page has other tabs: 3.10.0)
    for (const auto& [b, part] : L.parts) {
        if (!page.capture && hit(b, x, y))
            page.part_hover = part;
    }
    if (page.capture || page.mods.empty())
        return;
    if (page.mode == kLeave) {
        for (std::size_t j = 0; j < L.buttons.size(); ++j) {
            if (hit(L.buttons[j], x, y))
                page.button = static_cast<int>(j);
        }
        return;
    }
    if (page.mode == kWindow) {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        const Span span = shown_span(page, m);   // (a key may have changed the tab since it was drawn)
        for (std::size_t i = 0; i < L.rows.size(); ++i) {
            const std::size_t r = static_cast<std::size_t>(L.row_first) + i;
            if (hit(L.rows[i], x, y) && r < m.rows.size() && in_span(span, static_cast<int>(r)) && selectable(m.rows[r])) {
                page.row = static_cast<int>(r);
                page.row_fit = page.row;   // in sight: the list stays put
                page.on_buttons = false;
            }
        }
        for (std::size_t j = 0; j < L.buttons.size(); ++j) {
            if (hit(L.buttons[j], x, y)) {
                page.on_buttons = true;
                page.button = static_cast<int>(j);
            }
        }
        return;
    }
    for (std::size_t i = 0; i < L.mod_rows.size(); ++i) {
        const int at = L.mod_first + static_cast<int>(i);
        if (hit(L.mod_rows[i], x, y) && at < static_cast<int>(page.mods.size()) && at != page.mod) {
            page.mod = at;
            page.status.clear();
        }
    }
}

// A click at x, y: the right button is B; the left one presses what it
// points at (a switch turns its mod on or off, a mod's row or the Settings
// tab under its name shows its settings, the Info tab its info again, a hint
// does what it says).
void page_click(Page& page, const PageLayout& L, double x, double y, bool right_button, Env& env, double now)
{
    if (waits_for_any(page)) {
        // The new key (3.9.0), but on Cancel at the foot.
        for (const auto& [b, act] : L.hint_boxes) {
            if (!right_button && act == kBack && hit(b, x, y)) {
                page_act(page, kBack, env, now);
                return;
            }
        }
        wait_mouse(page, right_button != page.mouse_swapped ? VK_RBUTTON : VK_LBUTTON, env, now);
        return;
    }
    page.click_at = now;
    if (right_button) {
        page_act(page, kBack, env, now);
        return;
    }
    if (just_opened(page, now))
        return;
    if (page.capture)
        return;   // a mouse button is no key for a mod (but for one that takes any)
    // A scrollbar: held, the list goes with it (taken off its thumb, the
    // thumb first jumps to the mouse).
    if (!page.mods.empty() && (page.mode == kList || page.mode == kWindow)) {
        const ScrollBar& b = page.mode == kList ? L.mod_bar : L.row_bar;
        if (hit(b.grab, x, y)) {
            const bool on_thumb = y >= b.thumb.y && y < b.thumb.y + b.thumb.h;
            page.drag = page.mode == kList ? kModBar : kRowBar;
            page.drag_grab = on_thumb ? y - b.thumb.y : b.thumb.h / 2;
            page_drag(page, L, y);
            return;
        }
    }
    for (const auto& [b, act] : L.hint_boxes) {
        if (act >= 0 && hit(b, x, y)) {
            page.repeats = 0;
            page_act(page, static_cast<Act>(act), env, now);
            return;
        }
    }
    if (page.mods.empty())
        return;
    if (page.mode == kLeave) {
        for (std::size_t j = 0; j < L.buttons.size(); ++j) {
            if (hit(L.buttons[j], x, y)) {
                page.button = static_cast<int>(j);
                press_leave(page, page.button, env);
                return;
            }
        }
        return;
    }
    if (page.mode == kWindow) {
        // The Info tab: the mod's info again, the changes kept (as Ok).
        if (hit(L.info_tab, x, y)) {
            close_window(page, true);
            return;
        }
        for (std::size_t j = 0; j < L.buttons.size(); ++j) {
            if (hit(L.buttons[j], x, y)) {
                close_window(page, j == 0);
                return;
            }
        }
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        for (const auto& [b, part] : L.parts) {
            if (!hit(b, x, y))
                continue;
            if (const auto parts = parts_of(m); part < static_cast<int>(parts.size()) && part != part_at(parts, page.row))
                show_part(page, parts[static_cast<std::size_t>(part)]);
            return;
        }
        const Span span = shown_span(page, m);
        for (std::size_t i = 0; i < L.rows.size(); ++i) {
            const std::size_t r = static_cast<std::size_t>(L.row_first) + i;
            if (hit(L.rows[i], x, y) && r < m.rows.size() && in_span(span, static_cast<int>(r)) && selectable(m.rows[r])) {
                page.row = static_cast<int>(r);
                page.row_fit = page.row;
                page.on_buttons = false;
                page.repeats = 0;
                page_act(page, kAccept, env, now);
                return;
            }
        }
        // The mod list beside them: back to it, the changes kept, and the
        // click is the list's (a click on the mod shown, off its switch, does
        // nothing).
        int at = -1;
        bool on_switch = false;
        for (std::size_t i = 0; i < L.mod_rows.size(); ++i) {
            if (hit(L.mod_rows[i], x, y)) {
                at = L.mod_first + static_cast<int>(i);
                on_switch = i < L.switches.size() && hit(L.switches[i], x, y);
            }
        }
        if (at < 0 || at >= static_cast<int>(page.mods.size()) || (at == page.mod && !on_switch))
            return;
        close_window(page, true);
    }
    for (std::size_t i = 0; i < L.switches.size(); ++i) {
        const int at = L.mod_first + static_cast<int>(i);
        if (hit(L.switches[i], x, y) && at < static_cast<int>(page.mods.size())) {
            page.mod = at;
            page.status.clear();
            set_on(page, at, !page.mods[static_cast<std::size_t>(at)].want_on);
            return;
        }
    }
    // The Settings tab: the highlighted mod's settings (greyed out for a mod
    // without settings: the info lines say why).
    if (hit(L.settings_tab, x, y)) {
        open_window(page);
        return;
    }
    if (hit(L.link, x, y)) {
        open_page(page, page.mods[static_cast<std::size_t>(page.mod)], env);
        return;
    }
    for (std::size_t i = 0; i < L.mod_rows.size(); ++i) {
        const int at = L.mod_first + static_cast<int>(i);
        if (hit(L.mod_rows[i], x, y) && at < static_cast<int>(page.mods.size())) {
            page.mod = at;
            page.status.clear();
            open_window(page);
            return;
        }
    }
}
