// ---------------------------------------- no icons beside the rows (3.10.0) ----
// The start menu's rows are words only, and the pause menu's are to look like
// them: the icons beside its rows go, those of the game's own rows too, and the
// words stand where the icons were.
//
// How: as the pause menu is built, VISE puts its rows in and then lets the game
// go on, which first calls the function at kRowsDone, with the menu's widgets,
// before anything is drawn. There each row's box with the icon, and the dot that
// can be on it (Store has one when it has something new), is moved far off the
// screen, and the words that much to the left. Only margins change: nothing is
// taken out, every part keeps its size, and the list stays as it was for the
// game and for VISE. That is on the game's own UI thread, once each time the
// menu is built (and for other screens, which have no such list: nothing
// happens there).
//
// Anything not as expected (another build of the game, a VISE without hooks):
// all rows keep their icons, and the log says why.
constexpr uint64_t kRowsDone = 0x57E5CF0, kIsPanel = 0x593240;
constexpr uint8_t kRowsDoneCode[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x78, 0x4D, 0x85,
                                     0xC0, 0x4C, 0x8D, 0x74, 0x24, 0x27, 0x48, 0x8D, 0x5C, 0x24, 0x40,
                                     0x48, 0x89, 0xCF, 0x48, 0x89, 0xD6, 0x41, 0x0F, 0x95, 0x06};
constexpr uint8_t kIsPanelCode[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x7C,
                                    0x24, 0x24, 0x48, 0x89, 0xCE, 0x48, 0x89, 0xF9};
// The widgets' classes (each one's table of functions) and what is where in them.
constexpr uint64_t kPanelClass = 0x6310470, kGridClass = 0x63100A0, kWordsClass = 0x61A2C90, kWordsClass2 = 0x61A38E0;
constexpr std::size_t kMargins = 0x30;                         // four numbers: left, top, right, bottom
constexpr std::size_t kFromStyle = 0x6C;                       // a mark for each of them (bit 0: left): it comes from the element's style
constexpr std::size_t kDirection = 0x68, kParent = 0x70;       // 1: left to right, 2: right to left, 0: as its parent
constexpr std::size_t kPart = 0x134;                           // which part of its row (or page) it is
constexpr std::size_t kChildren = 0x16C, kChildList = 0x170;   // of a panel: how many, and the list of them
constexpr std::size_t kWordsNumber = 0x198;                    // of words: the number they are kept under
constexpr uint32_t kSettingsWords = 0x2226FB22u;               // the words of the game's Settings row
constexpr uint32_t kIconBox = 0x36D4C0D8u, kBadge = 0x6D304680u, kDot = 0x8CC7FD61u, kRowWords = 0x20FF0BC7u;
// The menus are laid out 2160 high, whatever the screen has.
constexpr float kIconStep = 80.0f;   // from an icon's left edge to its row's words
constexpr float kAway = 20000.0f;    // off the screen

constexpr int kStockRows = 6, kMostRows = 16;

// What is moved in a row.
struct RowParts {
    uint8_t* words = nullptr;
    uint8_t* off[3] = {};   // the icon's box, and what can be on it
    int offs = 0;
};

uint8_t* g_game = nullptr;               // the game's image
void* volatile g_rows_done = nullptr;    // the way on to the game's function: VISE sets it before the hook goes in
std::atomic<bool> g_icons_stay{false};   // something wasn't as expected
std::atomic<bool> g_icons_told{false};

template <typename T>
T value_at(const uint8_t* p, std::size_t offset)
{
    T v;
    std::memcpy(&v, p + offset, sizeof v);
    return v;
}

struct RowWalk {
    int widgets = 0;
    bool list = false;    // the pause menu's list was there
    int rows = 0;         // its rows ...
    int without = 0;      // ... and those without an icon now
    bool strange = false; // a row isn't built as expected: none was touched
};

bool is_class(const uint8_t* widget, uint64_t table)
{
    return widget && value_at<uint8_t*>(widget, 0) == g_game + table;
}

// A widget's children; none for one that can't have any (the game's own test says so).
uint8_t* const* children_of(uint8_t* widget, uint32_t& count)
{
    using IsPanel = void*(VISE_CALL*)(void*);
    count = 0;
    if (!widget || !reinterpret_cast<IsPanel>(g_game + kIsPanel)(widget))
        return nullptr;
    const uint32_t n = value_at<uint32_t>(widget, kChildren);
    const auto list = value_at<uint8_t* const*>(widget, kChildList);
    if (!list || n > 512)
        return nullptr;
    count = n;
    return list;
}

bool are_words(const uint8_t* widget)
{
    return is_class(widget, kWordsClass) || is_class(widget, kWordsClass2);
}

// Whether the game's words with that number are in a row.
bool has_words(uint8_t* widget, uint32_t number, int depth)
{
    if (!widget || depth > 8)
        return false;
    if (are_words(widget))
        return value_at<uint32_t>(widget, kWordsNumber) == number;
    uint32_t n = 0;
    uint8_t* const* children = children_of(widget, n);
    for (uint32_t i = 0; i < n; ++i) {
        if (has_words(children[i], number, depth + 1))
            return true;
    }
    return false;
}

// Whether what is in it goes from left to right.
bool left_to_right(const uint8_t* widget)
{
    for (int i = 0; widget && i < 64; ++i) {
        if (const uint32_t way = value_at<uint32_t>(widget, kDirection))
            return way == 1;
        widget = value_at<const uint8_t*>(widget, kParent);
    }
    return true;
}

// A row's words and the box with its icon: side by side in a grid of its own.
bool parts_of_row(uint8_t* row, RowParts& parts)
{
    uint32_t n = 0;
    uint8_t* const* children = children_of(row, n);
    for (uint32_t i = 0; i < n; ++i) {
        if (!is_class(children[i], kGridClass))
            continue;
        uint32_t inside = 0;
        uint8_t* const* in = children_of(children[i], inside);
        bool icon = false;
        for (uint32_t k = 0; k < inside; ++k) {
            if (!in[k])
                continue;
            const uint32_t part = value_at<uint32_t>(in[k], kPart);
            if (part == kRowWords && are_words(in[k]) && !parts.words) {
                parts.words = in[k];
            } else if ((part == kIconBox || part == kBadge || part == kDot) && parts.offs < 3) {
                parts.off[parts.offs++] = in[k];
                icon = icon || (part == kIconBox && is_class(in[k], kPanelClass));
            }
        }
        const float at = parts.words ? value_at<float>(parts.words, kMargins) : 1e9f;
        return icon && std::abs(at) < 1000.0f && left_to_right(children[i]);
    }
    return false;
}

// The number is the element's own from then on, as the game has it: a style it puts on again (another text size, say)
// brings back only those that come from one.
void move_margin(uint8_t* widget, std::size_t which, float by)
{
    const float now = value_at<float>(widget, kMargins + 4 * which) + by;
    std::memcpy(widget + kMargins + 4 * which, &now, sizeof now);
    const auto marks = static_cast<uint16_t>(value_at<uint16_t>(widget, kFromStyle) & ~(1u << which));
    std::memcpy(widget + kFromStyle, &marks, sizeof marks);
}

// The pause menu's list has the game's own six rows, Settings the last of them, then those VISE added.
void look_for_rows(RowWalk& walk, uint8_t* widget, int depth)
{
    if (!widget || walk.list || depth > 32 || ++walk.widgets > 4096)
        return;
    uint32_t n = 0;
    uint8_t* const* children = children_of(widget, n);
    uint8_t* row[kMostRows] = {};
    int rows = 0;
    for (uint32_t i = 0; i < n && rows < kMostRows; ++i) {
        if (is_class(children[i], kPanelClass))
            row[rows++] = children[i];
    }
    if (rows > kStockRows && has_words(row[kStockRows - 1], kSettingsWords, 0)) {
        walk.list = true;
        walk.rows = rows;
        RowParts parts[kMostRows];
        for (int i = 0; i < rows; ++i)
            walk.strange = !parts_of_row(row[i], parts[i]) || walk.strange;
        for (int i = 0; i < rows && !walk.strange; ++i) {
            ++walk.without;
            if (value_at<float>(parts[i].off[0], kMargins) < -kAway / 2)
                continue;   // (it is already: the same list once more)
            for (int k = 0; k < parts[i].offs; ++k) {
                move_margin(parts[i].off[k], 0, -kAway);
                move_margin(parts[i].off[k], 2, kAway);
            }
            move_margin(parts[i].words, 0, -kIconStep);
        }
        return;
    }
    for (uint32_t i = 0; i < n; ++i)
        look_for_rows(walk, children[i], depth + 1);
}

// False: something in the menu isn't where it was expected.
bool look_guarded(RowWalk& walk, void* menu)
{
    __try {
        look_for_rows(walk, static_cast<uint8_t*>(menu), 0);
        return !walk.strange;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// In front of the game's function at kRowsDone, on its UI thread.
void* VISE_CALL on_rows_done(void* screen, void* menu, void* more)
{
    if (!g_icons_stay.load(std::memory_order_relaxed)) {
        RowWalk walk;
        if (!look_guarded(walk, menu)) {
            g_icons_stay = true;
            write_log(VISE_LOG_WARN, "the pause menu isn't built as expected: its rows keep their icons until the game restarts");
        } else if (walk.list && !g_icons_told.exchange(true)) {
            write_log(VISE_LOG_INFO, "the pause menu's " + std::to_string(walk.rows) + " rows: " + std::to_string(walk.without) +
                                         " without an icon now, as in the start menu");
        }
    }
    using RowsDone = void*(VISE_CALL*)(void*, void*, void*);
    return reinterpret_cast<RowsDone>(g_rows_done)(screen, menu, more);
}

bool same_code(const uint8_t* at, const uint8_t* code, std::size_t size)
{
    __try {
        return std::memcmp(at, code, size) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Steps in at kRowsDone, once this plugin's rows are given to VISE. False: not just now, try again.
bool rows_without_icons(Plugin& p)
{
    const vise_host_api_v1* host = p.host;
    const auto kept = [](const std::string& why) {
        write_log(VISE_LOG_INFO, "the pause menu's rows keep their icons: " + why);
        return true;
    };
    static constexpr char capability[] = "hooks";
    int32_t hooks = 0;
    if (host->size < offsetof(vise_host_api_v1, register_hook) + sizeof(void*) || !host->register_hook ||
        !host->target_image ||
        host->query_capability(host->ctx, {capability, sizeof capability - 1}, &hooks) != VISE_OK || !hooks)
        return kept("this VISE has no hooks for plugins");
    vise_target_image_info_v1 image{};
    image.size = sizeof image;
    if (host->target_image(host->ctx, &image) != VISE_OK || !image.base_address ||
        image.image_size < std::max({kRowsDone, kIsPanel, kPanelClass, kGridClass, kWordsClass2}) + 0x100)
        return kept("VISE doesn't say where the game is");
    uint8_t* const game = reinterpret_cast<uint8_t*>(static_cast<std::uintptr_t>(image.base_address));
    if (!same_code(game + kIsPanel, kIsPanelCode, sizeof kIsPanelCode))
        return kept("another build of the game, or another mod in the way");
    if (!p.have_entry && !p.have_line)
        return true;
    g_game = game;
    g_icons_stay = false;
    g_icons_told = false;
    vise_hook_desc_v1 desc{};
    desc.size = sizeof desc;
    desc.target_rva = kRowsDone;
    desc.detour = reinterpret_cast<void*>(&on_rows_done);
    desc.original = const_cast<void**>(&g_rows_done);
    desc.expected = kRowsDoneCode;
    desc.expected_len = sizeof kRowsDoneCode;
    vise_handle_t hook{};
    const vise_status_t status = host->register_hook(host->ctx, &desc, &hook);
    if (status == VISE_ERR_UNAVAILABLE)
        return false;
    if (status != VISE_OK)
        return kept(std::string("VISE refused the hook (") + status_name(status) + ")");
    return true;
}
