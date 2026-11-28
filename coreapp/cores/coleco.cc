// The ColecoVision descriptor (generic application). The BIOS (8 KB, from the stick, never in the repository) goes through the 16 KB ROM aperture
// with BANK 0; a cartridge image (.col / .rom / .bin, up to 64 KB, MegaCart paging from 64 KB) or an SG-1000 image (.sg, up to 48 KB) goes
// through BANK 4-7, padded with 0xFF, read back, then the machine is reset. Settings: RAM size (1 KB, 8 KB, 32 KB for the Super Game Module)
// and the joystick ports. The register block is cores/coleco/rtl/trx/coleco_regs.v.
#include "hk_defaults.h"
#include "ctx.h"
#include "memops.h"
#include "boot.h"
#include "engines.h"
#include "coleco_regs.h"
#include "cores.h"
#include <stdio.h>
#include <string.h>

struct ColecoState {
    bool cart;
    bool sg;
    char cart_name[56];
    char cart_path[FS_PATH_MAX];
};

static ColecoState *cv_state(CoreCtx *c)
{
    if (!c->state) {
        c->state = new ColecoState();
        memset(c->state, 0, sizeof(ColecoState));
    }
    return (ColecoState *)c->state;
}

// ---- settings ------------------------------------------------------------------------------------------------------------------
#define KEY_RAM "RAM (at next reset)"
static const char *const ram_names[] = { "1 KB (ColecoVision)", "8 KB", "32 KB (Super Game Module)" };
static const char *const joy_names[] = { "Player 1 = port 2", "Player 1 = port 1" };
static const RegBind b_ram = { CV_RAM_MODE, 0, 3, 0 };
static const RegBind b_joy = { CV_JOY_SWAP, 0, 1, 0 };
static const Setting settings[2] = {
    { KEY_RAM, ram_names, 3, 0, WHEN_RESET, 0, &b_ram, 0, 0, 0, 0, "RAM" },
    { "Joystick ports", joy_names, 2, 0, WHEN_LIVE, 0, &b_joy },
};

// ---- the 16 KB aperture ----------------------------------------------------------------------------------------------------------
static int put_bank(CoreCtx *c, int bank, const uint8_t *data, uint32_t n, const char *role, char *msg, int msglen)
{
    static uint8_t back[CV_BANK_BYTES];
    c->io->wr(CV_BANK, (uint8_t)bank);
    if (c->io->rd(CV_BANK) != bank) {
        snprintf(msg, msglen, "ColecoVision: the core did not take BANK %d for the %s", bank, role);
        return 1;
    }
    c->io->rom_write(0, data, n);
    c->io->rom_read(0, back, n);
    c->io->wr(CV_BANK, 0);
    if (memcmp(back, data, n) != 0) {
        snprintf(msg, msglen, "ColecoVision: the core did not take the %s (read-back differs)", role);
        return 1;
    }
    return 0;
}

static int op_put_bios(CoreCtx *c, const OpArgs &a, OpOut &o)
{
    if (a.len(0) != CV_BIOS_BYTES) {
        snprintf(o.msg, o.msglen, "BIOS: %u bytes, the machine takes %u", (unsigned)a.len(0), (unsigned)CV_BIOS_BYTES);
        return OPE_FAILED;
    }
    return put_bank(c, CV_BANK_BIOS, a.p(0), CV_BIOS_BYTES, "BIOS", o.msg, o.msglen) ? OPE_FAILED : OPE_OK;
}
static const ArgSpec rom_arg[] = { ARG_BLOB("data") };

static const RomSpec roms[1] = {
    { "BIOS", { "coleco.rom", "colecovision.rom", "bios.col", "colecobios.rom", "boot.rom", 0 }, { CV_BIOS_BYTES, 0 }, true, 0, "coleco.put_bios" },
};

// ---- control -------------------------------------------------------------------------------------------------------------------
static int cv_init(CoreCtx *c, char *, int)
{
    c->io->mode_reset(true);
    return 0;
}

static int cv_release(CoreCtx *c, char *, int)
{
    c->io->mode_reset(false);
    return 0;
}

// ---- cartridges ------------------------------------------------------------------------------------------------------------------
// The whole 64 KB array is written (the image, then 0xFF), so a smaller image never sees the bytes of the one before.
static int cart_put(CoreCtx *c, const uint8_t *img, uint32_t n, char *msg, int msglen)
{
    static uint8_t chunk[CV_BANK_BYTES];
    for (uint32_t b = 0; b < CV_CART_MAX / CV_BANK_BYTES; b++) {
        uint32_t o = b * CV_BANK_BYTES;
        memset(chunk, 0xFF, sizeof(chunk));
        if (o < n) {
            memcpy(chunk, img + o, n - o < CV_BANK_BYTES ? n - o : CV_BANK_BYTES);
        }
        if (put_bank(c, CV_BANK_CART + (int)b, chunk, CV_BANK_BYTES, "cartridge image", msg, msglen)) {
            return 1;
        }
    }
    return 0;
}

static int cart_load(CoreCtx *c, const char *path, char *msg, int msglen)
{
    static uint8_t img[CV_CART_MAX];
    ColecoState *st = cv_state(c);
    MediaLoading loading(c);
    const char *dot = strrchr(path, '.');
    bool sg = dot && (strcmp(dot, ".sg") == 0 || strcmp(dot, ".SG") == 0);
    CoreFile *f = c->fs->open(path, false);
    if (!f) {
        snprintf(msg, msglen, "cannot open %s", path);
        return 1;
    }
    uint32_t n = fs_size32(f->size());
    uint32_t max = sg ? 49152u : CV_CART_MAX;
    if (n == 0 || n > max) {
        c->fs->close(f);
        snprintf(msg, msglen, "This core takes %s images of up to %u KB (this one is %u bytes).", sg ? "SG-1000" : "cartridge",
                 (unsigned)(max >> 10), (unsigned)n);
        return 1;
    }
    bool ok = f->read(0, img, n);
    c->fs->close(f);
    if (!ok) {
        snprintf(msg, msglen, "cannot read %s (the medium is gone?)", path);
        return 1;
    }
    if (cart_put(c, img, n, msg, msglen)) {
        return 1;
    }
    c->io->wr(CV_CART_PAGES, (uint8_t)(((n - 1) >> 14) & 0x3F));
    c->io->wr(CV_SG1000, sg ? 1 : 0);
    st->cart = true;
    st->sg = sg;
    const char *slash = strrchr(path, '/');
    fs_short_name(st->cart_name, sizeof(st->cart_name), slash ? slash + 1 : path);
    snprintf(st->cart_path, sizeof(st->cart_path), "%s", path);
    c->program_loaded = true;
    mount_notify(c, 0);
    printf("[coleco] %s image %s, %u bytes, pages %u; reset\n", sg ? "SG-1000" : "cartridge", st->cart_name, (unsigned)n,
           (unsigned)((n - 1) >> 14));
    return boot_cold_reset(c, msg, msglen);
}
static int op_cart_load(CoreCtx *c, const OpArgs &a, OpOut &o) { return cart_load(c, a.s(0), o.msg, o.msglen) ? OPE_FAILED : OPE_OK; }

static int cart_eject(CoreCtx *c, char *msg, int msglen)
{
    ColecoState *st = cv_state(c);
    if (cart_put(c, 0, 0, msg, msglen)) {
        return 1;
    }
    c->io->wr(CV_CART_PAGES, 1);
    c->io->wr(CV_SG1000, 0);
    st->cart = false;
    st->sg = false;
    st->cart_name[0] = 0;
    st->cart_path[0] = 0;
    c->program_loaded = false;
    mount_notify(c, 0);
    return boot_cold_reset(c, msg, msglen);
}
static int op_cart_eject(CoreCtx *c, const OpArgs &, OpOut &o) { return cart_eject(c, o.msg, o.msglen) ? OPE_FAILED : OPE_OK; }

static const ArgSpec path_arg[] = { ARG_PATH("path") };

static const char *const slot_names[] = { "Cartridge" };
static const char *slot_spec(CoreCtx *c, int)
{
    ColecoState *st = cv_state(c);
    return st->cart && st->cart_path[0] ? st->cart_path : 0;
}
static int slot_mount(CoreCtx *c, int, const char *spec, char *msg, int msglen) { return cart_load(c, spec, msg, msglen); }
static int slot_eject(CoreCtx *c, int, char *msg, int msglen) { return cart_eject(c, msg, msglen); }
static const MountSlots mount_slots = { 1, slot_names, slot_spec, slot_mount, slot_eject };
static const char *cart_name(CoreCtx *c) { ColecoState *st = cv_state(c); return st->cart_name[0] ? st->cart_name : 0; }

static const OpBind file_bind[] = { B_FILE("path") };
static const FileAction cart_actions[] = { { "Run cartridge", "coleco.cart_load", file_bind, 1, true, 0, 0 } };
static const FileAction sg_actions[] = { { "Run SG-1000 cartridge", "coleco.cart_load", file_bind, 1, true, 0, 0 } };
static const FileType filetypes[4] = {
    { ".col", cart_actions, 1 },
    { ".rom", cart_actions, 1 },
    { ".bin", cart_actions, 1 },
    { ".sg", sg_actions, 1 },
};

static const Task tasks[3] = {
    { "Reset", "machine.cold_reset", 0, 0, true },
    { "Reload ROMs, reset", "machine.reload_roms", 0, 0, true },
    { "Eject cartridge", "coleco.cart_eject", 0, 0, true },
};

static const MediaSlot media[] = {
    { "Cartridge", "coleco.cartridge", 0, 0, 0, 0, ".col", "Run cartridge", 0, "Eject cartridge" },
};

static const MemRegion cv_mem_regions[] = { { 0, 0x10000, MK_RAM, 0, 0, "Z80 memory" } };
static const MemMap cv_mem = { cv_mem_regions, 1, true, 0 };

static void cv_register(OpRegistry &r)
{
    r.contributor("coleco");
    MEM_OPS(r, cv_mem, 0xFFFF);
    r.add_op("coleco.put_bios", rom_arg, 1, op_put_bios);
    r.add_op("coleco.cart_load", path_arg, 1, op_cart_load);
    r.add_op("coleco.cart_eject", 0, 0, op_cart_eject);
    r.add_state("coleco.cartridge", cart_name);
}

static const char *const caps[] = { "cartridge" };

extern const CoreDesc coleco_desc;
const CoreDesc coleco_desc = {
    { 'C', 'O', 'L', 'V' },
    "ColecoVision",
    "ColecoVision",
    "COLECO",
    "coleco",
    "ColecoVision Settings",
    1,
    roms, 1,
    settings, 2,
    tasks, 3,
    filetypes, 4,
    media, 1,
    // 272 x 236 (the VDP's 256 x 192 with its border) shown 3 x 3 (816 x 708), centred on 1920 x 1080
    { CV_FB_W, CV_FB_H, 3, 552, 186, CV_FB_ADDR, CV_FB_STRIDE_BYTES, 4, CV_FB_LATEST, CV_FRAME_SEQ, CV_FB_BASE, CV_FB_STRIDE },
    { CV_STATUS, CV_ST_HELD, 200 },
    cv_init, cv_release, 0, 20,
    0, 0, false,
    0, 0,
    cv_register,
    caps, 1,
    false, false, 0, 0, 0, 0, 0, 0, 0,
    0,                                         // type_op
    "coleco.cart_load",                        // run_op
    0,                                         // cold_ram_bytes
    0, 0, 0, 0,                                // cold_start, id_feat_reg, id_feat_mask, id_feat_val
    0, 0,                                      // menu_rec, menu_rec_n
    0,                                         // core_id
    0, 0,                                      // report_regs, n
    0, false, 0, 0, false,                     // rawkeys, own_volume, pad, live_ms, menu_first
    0, 0,                                      // media_flush, media_pending
    &mount_slots,
    &hk_console,
    0, false, 0,                               // alt_video, no_tone, rom_key
    "RAM",                                     // machine_info
};
