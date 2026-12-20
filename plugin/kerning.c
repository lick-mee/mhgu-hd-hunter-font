// HD Hunter Font kerning: closes up pairs such as "Va", "To" and "r." in the 2x font.
//
// MHGU Recomp's FixKerning gives every letter even margins, but kerns only fonts of the game's own size (24 px). This
// adds the pairs for the 48 px font. The game places text letter by letter: main+0xA45E64 (text, glyph node) moves the
// line's pen on past the letter just placed; alignment happens afterwards, from the pen. After it ran (and the recomp's
// own handler, which is part of the original here) a kerned letter and the pen are both moved closer by the pair's value.
//
// The pairs are measured for letters with even margins, so nothing is done while FixKerning is off (or on an emulator,
// which has no such fix): the recomp changes a letter's advance from its cell width to its cut width, which shows it.
#include "forge.h"
#include "kerning_table.h"

#define PLACE_GLYPH 0xA45E64
#define TEXT_MODE 0x2C     // 3: a layout without a pen
#define TEXT_VERTICAL 0x44
#define TEXT_LINE 0x50     // the line being set, its pen x at +4
#define NODE_ADVANCE 0x04
#define NODE_ENTRY 0x0C    // the font's entry: code, then the two words in g_glyph
#define NODE_X 0x10
#define NODE_QUAD_W 0x18   // cell width x scale

#define U(p) (*(volatile u32 *)(p))
#define F(p) (*(volatile float *)(p))

void *memset(void *d, int c, u32 n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }

static u32 g_original;
static bool g_margins; // FixKerning is on
static bool g_logged;

// The last letter set, per text (hashed: several threads can lay out text). pen: where it left the line's pen; a letter
// starting anywhere else doesn't follow it.
static struct { u32 text, line, pen; int glyph; } g_last[64];

static void place_glyph(u32 text, u32 node) {
    void (*original)(u32, u32) = (void (*)(u32, u32))g_original;
    u32 entry = U(node + NODE_ENTRY), line = U(text + TEXT_LINE);
    if (!entry || !line || U(text + TEXT_MODE) == 3 || U(text + TEXT_VERTICAL)) { original(text, node); return; }
    u32 slot = ((text >> 4) ^ (text >> 10)) & 63, pen = U(line + 4), code = U(entry);
    float cell = F(node + NODE_ADVANCE);
    original(text, node);

    int i = code < LATIN_END ? g_index[code] : -1;
    if (i < 0 || U(entry + 4) != g_glyph[i].a || U(entry + 8) != g_glyph[i].b) { g_last[slot].text = 0; return; }
    u32 width = g_glyph[i].b & 0xFFF;
    if (!width) { g_last[slot].text = 0; return; }
    if (F(node + NODE_ADVANCE) != cell) g_margins = true;
    else if (g_glyph[i].width != width) g_margins = false;

    if (g_margins && g_last[slot].text == text && g_last[slot].line == line && g_last[slot].pen == pen) {
        int k = g_kern[g_last[slot].glyph][i];
        if (k) {
            float d = (float)k * F(node + NODE_QUAD_W) / (float)width;
            F(node + NODE_X) += d;
            F(node + NODE_ADVANCE) += d;
            F(line + 4) += d;
            if (!g_logged) {
                g_logged = true;
                forge_log(LOG_INFO, "hd-hunter-font: kerning active (%d pairs)", PAIRS);
            }
        }
    }
    g_last[slot].glyph = i;
    g_last[slot].line = line;
    g_last[slot].pen = U(line + 4);
    g_last[slot].text = text;
}

EXPORT void forge_onLoad(ForgePluginInfo *info) {
    static const char name[] = "HD Hunter Font kerning " PLUGIN_VERSION;
    if (!info) return;
    info->major = 1; info->minor = 5; info->patch = 1;
    memset(info->name, 0, sizeof info->name);
    for (u32 i = 0; i < sizeof name; i++) info->name[i] = name[i];
}

EXPORT void forge_onInit(void) {
    u32 target = forge_mem_getMainTextAddr() + PLACE_GLYPH;
    if (U(target) != 0xE590202C || U(target + 4) != 0xE3520003) {
        forge_log(LOG_WARN, "hd-hunter-font: unexpected game code, kerning off (needs MHGU 1.4.0)");
        return;
    }
    ForgeHook hook;
    forge_hook_create(&hook, target, (u32)place_glyph, &g_original);
    forge_log(g_original ? LOG_INFO : LOG_WARN, "hd-hunter-font: %s", g_original ? "kerning pairs loaded" : "hook FAILED, no kerning");
}
