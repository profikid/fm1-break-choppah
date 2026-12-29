/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the GLOBAL page, an accordion: CONNECT (MIDI's ports and clock, the channel, LINK), PLAY (pitch, snap,
 * the layer's voices), SYSTEM (RESET ALL); and HOME's second part, the split. (Part of app.c's unity: included there in order.) */
int app_link_sysex(const uint8_t *p, uint32_t n, uint32_t from);

static void reset_all(void);             /* (below, with the break's change) */
static uint32_t pitch_range_limit(void);
static void pitch_range_text(char *t);
/* the GLOBAL page's parts (ui.gpage; their numbers kept from before the accordion: GROOVE's place is SYSTEM's) and
 * its sections (the accordion, below with draw_global) */
#define GPARTS 7u
#define GSECS 4u                         /* CONNECT (MIDI, CHANNEL, LINK), PLAY (PITCH, VOICES), SYSTEM, PACK */
static const char *const MO_NAME[3] = {"NOTES", "CC", "PC"};
/* the GLOBAL page's knobs: clock in, clock out, Bluetooth, where MIDI goes */
static const char *const MIDI_TO_NAME[3] = {"USB+BT", "USB", "BT"};
/* GLOBAL's LINK (8 Dec 2026): explicit one-to-one CHOPPAH pairing over the existing BLE-MIDI link.
 * Discovery alternates scan and advertising while this page is open; it never connects automatically.
 * The sender chooses a discovered FM-1 with SEL. The receiver is moved to an incoming-request screen and
 * must approve with SEL (HOME declines). The sender waits for that approval; both sides then agree lead/follow
 * from time on the LINK page and device ID. There is no manual role or AUTO-reconnect control and no multi-device
 * chain. A generic Bluetooth MIDI device is not offered as a CHOPPAH. A computer's existing Bluetooth MIDI
 * connection occupies the radio and prevents LINK. The receiver's later bank-2 replacement approval is separate.
 * The radio still holds one connection at a time (bt/ble/ble_ll.c). See tests/scenarios/link.txt and
 * tests/scenarios/link_auto.txt; physical two-device approval/disconnect remains a hardware acceptance check. */
enum { LR_OFF, LR_LEAD, LR_FOLLOW, LR_OWN };
static const char *const LINK_ROLE[4] = {"OFF", "LEAD", "FOLLOW", "YOUR OWN"};
#define LK_SCAN_MS 2400u                 /* long enough to show/select a nearby device */
#define LK_ADV_MS 1200u                  /* keep advertising windows frequent for the other FM-1 */
#define LK_ADV_RND 1800u                 /* desynchronise two devices opened together */
#define LK_CONN_MS 3000u                 /* a connect given up after this (and up to 1.5 s more, random) */
#define LK_HELLO_MS 600u                 /* the hello sent again until it's answered, */
#define LK_HELLO_WAIT 30000u             /* receiver has time to approve */
#define LK_SKIP_MS 20000u                /* an FM-1 that isn't a CHOPPAH on its LINK page: not tried again for this long */
#define LK_NO_ID (UINT16_MAX + 1u)        /* outside the 16-bit ID range; the chip ID wasn't available */
enum { LK_HELLO = 1, LK_BYE = 2 };       /* the link's SysEx: F0 7D 43 4C CMD ... F7 */
#define LKF_HERE 1u                      /* hello flags: on its LINK page, */
#define LKF_REPLY 2u                     /* an answer to the other's hello, */
#define LKF_CEN 4u                       /* the one that connected */
static struct {
    uint8_t row;                         /* the device the cursor is on (K1) */
    uint8_t scanning;                    /* we asked the radio to scan */
    uint8_t was;                         /* plat_ble_device last pass */
    uint8_t asked;                       /* a connect we asked for (to the name in name): 1 by hand, 2 the page's own,
                                          * 3 AUTO's */
    uint8_t off;                         /* K2 let it go: no linking by itself until K2 links, the page opens again or
                                          * the FM-1 restarts */
    uint8_t here;                        /* the page was on screen last pass */
    uint8_t hosted;                      /* plat_ble_linked last pass (something connected to us) */
    uint8_t peer;                        /* the other's a CHOPPAH: 0 not known, 1 our hello waits, 2 agreed */
    uint8_t pending;
    uint16_t pending_age, pending_id;
    uint8_t pending_fl;
    uint32_t pending_t;
    uint8_t cen;                         /* (with peer) we connected to it */
    uint8_t ph_scan;                     /* the turn: scanning (1) or advertising (0) */
    uint8_t sx_on, sx_bad;                /* a SysEx coming in from a link; overflow is discarded */
    uint16_t sx_n;
    uint8_t sx[600];
    uint16_t my_age;                     /* our time on the page as the hello said it (100 ms; kept for the link) */
    uint32_t sx_from;
    uint32_t here_t;                     /* when the page came on screen */
    uint32_t ph_t, ph_len;               /* the turn: when it began, how long it lasts */
    uint32_t conn_t, conn_len;           /* the connect asked for: when, its patience */
    uint32_t hello_t0, hello_t;          /* our hello: first sent, last sent */
    uint32_t pick_t;                     /* K1 turned (the scan stays on while you pick) */
    uint32_t rnd;
    uint32_t skip_t[4];
    char skip[4][15];                    /* FM-1s that answered off their page, or not at all */
    char name[21];                       /* the device asked for, then linked to (or, connected to, the other's) */
} lk;
static void text_cpy(char *d, const char *s, uint32_t n)   /* at most n - 1 characters, ended */
{
    uint32_t i;
    for (i = 0; i + 1u < n && s[i]; i++)
        d[i] = s[i];
    d[i] = 0;
}
static int text_same(const char *a, const char *b, uint32_t n)   /* the first n characters alike (or both ended) */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (a[i] != b[i])
            return 0;
        if (!a[i])
            return 1;
    }
    return 1;
}
static uint32_t link_rand(uint32_t n)    /* 0 .. n - 1 (xorshift; seeded from the chip's id and the time) */
{
    uint32_t x = lk.rnd ? lk.rnd : 0x9E3779B9u ^ plat_ms();
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    lk.rnd = x;
    return n ? x % n : 0u;
}
static uint32_t link_found(void)         /* the devices the scan heard */
{
    uint32_t n = 0u;
    while (n < 8u && plat_ble_found((int)n, 0, 0))
        n++;
    return n;
}
static uint32_t link_role(void)
{
    if (set.clk_in)
        return LR_FOLLOW;
    if (set.clk_out && (set.midi_out & MO_NOTES))
        return LR_LEAD;
    return !set.clk_out && !(set.midi_out & MO_NOTES) ? LR_OFF : LR_OWN;
}
static void link_set_role(uint32_t r)    /* OFF, LEAD or FOLLOW: what goes out and what is followed, set at once */
{
    set.clk_out = r != LR_OFF;           /* (FOLLOW too: it passes the clock on, never back where it comes from) */
    set.midi_out = (uint8_t)(r == LR_LEAD ? set.midi_out | MO_NOTES : r == LR_OFF ? set.midi_out & ~MO_NOTES
                             : set.midi_out);
    if (r != LR_OFF && set.midi_to == 1u)
        set.midi_to = 0u;                /* (MIDI TO USB alone would keep it off the link: USB+BT) */
    if (set.clk_in != (r == LR_FOLLOW)) {
        set.clk_in = r == LR_FOLLOW;
        if (!set.clk_in) {               /* (the tempo is the knob's again) */
            ext.i = ext.n = 0u;
            ext.run = 0u;
            ext.bpm = 0.0f;
        }
    }
    changed();
}
/* this FM-1's id as the others see it in their lists ("FM-1 " and four hex digits from the flash's unique ID,
 * fm1-base's way: device/bt_own.c own_addr, bt/ble/ble_host.c gap_name); 0x10000: no ID (the radio made one up) */
static uint32_t link_id(void)
{
    const uint8_t *u = plat_chip_uid();
    uint32_t h = 2166136261u, i = 1;
    while (u && i < 16u && u[i] == u[0])
        i++;
    if (!u || i >= 16u)
        return LK_NO_ID;
    for (i = 0; i < 16u; i++)
        h = (h ^ u[i]) * 16777619u;
    h ^= h >> 16;
    return h & 0xFFFFu;
}
static void link_hex(uint32_t id, char *t)   /* "FM-1 XXXX" (t: 10 bytes) */
{
    static const char HEX[] = "0123456789ABCDEF";
    uint32_t i;
    text_cpy(t, "FM-1 ", 10u);
    for (i = 0; i < 4u; i++)
        t[5u + i] = HEX[id >> (12u - 4u * i) & 15u];
    t[9] = 0;
}
static int link_skipped(const char *nm)
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (lk.skip[i][0] && plat_ms() - lk.skip_t[i] < LK_SKIP_MS && text_same(nm, lk.skip[i], 14u))
            return 1;
    return 0;
}
static void link_skip(const char *nm)
{
    uint32_t i, k = 0;
    for (i = 1; i < 4u; i++)
        if (lk.skip_t[i] < lk.skip_t[k])
            k = i;
    text_cpy(lk.skip[k], nm, sizeof lk.skip[k]);
    lk.skip_t[k] = plat_ms();
}
static void link_turn_adv(uint32_t ms)   /* the next turn: advertise this long, then scan */
{
    lk.ph_scan = 0u;
    lk.ph_t = plat_ms();
    lk.ph_len = ms;
}
static void link_connect(uint32_t i, uint32_t how)
{
    char nm[21];
    nm[0] = 0;
    if (!plat_ble_found((int)i, nm, 0) || plat_ble_connect((int)i)) {
        if (how == 1u)
            app_warn("NOT LINKED", "WAIT, THEN K2");
        return;
    }
    text_cpy(lk.name, nm, sizeof lk.name);
    lk.asked = (uint8_t)how;
    lk.scanning = 0u;                    /* (connecting stops the scan) */
    lk.conn_t = plat_ms();
    lk.conn_len = LK_CONN_MS + link_rand(1500u);
    app_say("LINK", "CONNECTING");
}
/* the link's own SysEx out, to the link it's for (TO_BLE_DEV: the one we connected to; TO_BLE_HOST: the one that
 * connected to us), USB-MIDI packets as fm1-base's queues take them */
static void link_sysex(const uint8_t *b, uint32_t n, uint32_t to)
{
    uint32_t i = 0;
    while (i < n) {
        uint32_t k = n - i > 3u ? 3u : n - i, cin = 4u, pkt;
        if (b[i + k - 1u] == 0xF7u)
            cin = 4u + k;                /* (5, 6, 7: the SysEx ends with 1, 2 or 3 bytes) */
        pkt = cin | (uint32_t)b[i] << 8 | (k > 1u ? (uint32_t)b[i + 1u] << 16 : 0u) |
              (k > 2u ? (uint32_t)b[i + 2u] << 24 : 0u);
        plat_midi_send(pkt, to);
        i += k;
    }
}
/* Pack replies return only to the BLE peer that issued the read request. */
static void link_reply_send(const uint8_t *b, uint32_t n, uint32_t to)
{
    link_sysex(b, n, to);
}
static uint32_t link_age(void)           /* our time on the page, 100 ms (0 off it) */
{
    uint32_t a = lk.here ? (plat_ms() - lk.here_t) / 100u : 0u;
    return a > 0x3FFFu ? 0x3FFFu : a;
}
static void link_hello(uint32_t reply, uint32_t to)
{
    uint32_t id = link_id() & 0xFFFFu;
    uint8_t b[13];
    b[0] = 0xF0u, b[1] = 0x7Du, b[2] = 0x43u, b[3] = 0x4Cu, b[4] = LK_HELLO;
    b[5] = (uint8_t)(lk.my_age >> 7 & 0x7Fu);
    b[6] = (uint8_t)(lk.my_age & 0x7Fu);
    b[7] = (uint8_t)(id >> 12 & 15u), b[8] = (uint8_t)(id >> 8 & 15u), b[9] = (uint8_t)(id >> 4 & 15u);
    b[10] = (uint8_t)(id & 15u);
    b[11] = (uint8_t)((lk.here ? LKF_HERE : 0u) | (reply ? LKF_REPLY : 0u) | (to == TO_BLE_DEV ? LKF_CEN : 0u));
    b[12] = 0xF7u;
    link_sysex(b, sizeof b, to);
}
static void link_bye(uint32_t to)
{
    static const uint8_t B[6] = {0xF0u, 0x7Du, 0x43u, 0x4Cu, LK_BYE, 0xF7u};
    link_sysex(B, sizeof B, to);
}
/* who leads: both on the page, the one there first (more than a second apart), else the higher id, else the one that
 * connected. Both sides work it out from the same two hellos, so they agree. 0: keep the roles (one of them off its
 * page: AUTO linking again, or a link by hand) */
static uint32_t link_decide(uint32_t th_age, uint32_t th_id, uint32_t th_fl)
{
    uint32_t me = link_id() & 0xFFFFu;
    int32_t d = (int32_t)lk.my_age - (int32_t)th_age;
    if (!lk.here || !(th_fl & LKF_HERE))
        return 0u;
    if (d > 10 || d < -10)
        return d > 0 ? LR_LEAD : LR_FOLLOW;
    if (me != th_id)
        return me > th_id ? LR_LEAD : LR_FOLLOW;
    return lk.cen ? LR_LEAD : LR_FOLLOW;
}
static void link_agree(uint32_t th_age, uint32_t th_id, uint32_t th_fl)
{
    uint32_t r = link_decide(th_age, th_id, th_fl);
    lk.peer = 2u;
    if (r && r != link_role()) {
        link_set_role(r);
        app_say("LINKED", r == LR_LEAD ? "THIS ONE LEADS" : "THIS ONE FOLLOWS");
    } else
        app_say("LINKED", lk.name[0] ? lk.name : "CHOPPAH");
    ui.redraw |= RG_BLOCKS;
    foot_dirty = 1u;
}
static void link_msg(void)               /* a whole SysEx from a link: F0 .. F7 in lk.sx */
{
    const uint8_t *b = lk.sx;
    uint32_t to = lk.sx_from;
    if (lk.sx_n < 6u || b[1] != 0x7Du || b[2] != 0x43u)
        return;
    if (b[3] == 0x48u) {
        uint32_t cmd = b[4] & 15u;
        /* Remote pack access is read-only until receiver-side approval exists. */
        if (cmd == 1u || cmd == 5u || cmd == 7u || cmd == 9u || cmd == 15u)
            (void)app_link_sysex(b + 1u, lk.sx_n - 2u, to);
        return;
    }
    if (b[3] != 0x4Cu)
        return;
    if (b[4] == LK_BYE) {                /* the other let go */
        lk.off = 1u;
        lk.pending = 0u;
        lk.peer = 0u;
        plat_ble_disconnect();
        app_say("LINK", "THE OTHER LET GO");
        ui.redraw |= RG_BLOCKS;
        return;
    }
    if (b[4] != LK_HELLO || lk.sx_n < 13u)
        return;
    uint32_t age = (uint32_t)b[5] << 7 | b[6], id = (uint32_t)b[7] << 12 | (uint32_t)b[8] << 8 | (uint32_t)b[9] << 4 | b[10];
    uint32_t fl = b[11];
    if (to == TO_BLE_HOST) {
        if (!(fl & LKF_HERE)) { link_bye(TO_BLE_HOST); plat_ble_disconnect(); return; }
        if (lk.peer == 2u && !lk.cen) { link_hello(1u, TO_BLE_HOST); return; }
        lk.cen = 0u; lk.my_age = (uint16_t)link_age(); link_hex(id, lk.name);
        if (!lk.pending) lk.pending_t = plat_ms();
        lk.pending = 1u; lk.pending_age = (uint16_t)age; lk.pending_id = (uint16_t)id;
        lk.pending_fl = (uint8_t)fl;
        app_say("LINK REQUEST", "PRESS SEL TO APPROVE");
        ui.page = PG_GLOBAL; ui.gpage = GP_LINK; ui.redraw |= RG_ALL;
        return;
    }
    if (!(fl & LKF_REPLY)) {             /* (we connected, but it said hello first: answer) */
        link_hello(1u, TO_BLE_DEV);
        if (lk.peer == 2u)
            return;
    } else if (lk.peer == 2u)
        return;
    if (lk.asked == 2u && lk.here && !(fl & LKF_HERE)) {   /* found by the page, but not on its own: let it be */
        link_skip(lk.name);
        lk.peer = 0u;
        plat_ble_disconnect();
        app_say("NOT LINKED", "IT'S NOT ON ITS LINK PAGE");
        link_turn_adv(LK_ADV_MS);
        return;
    }
    lk.cen = 1u;
    link_agree(age, id, fl);
}
/* app_loop's MIDI in: a SysEx from a Bluetooth link, gathered (1: taken). Its packets' first byte is F0, then data
 * (or F7) until the F7 (the host's script gives every byte as a status: so read by bytes, not by CIN) */
static int link_sx(uint32_t pkt)
{
    uint32_t st = pkt >> 8 & 0xFFu, from = plat_midi_in_from(), i;
    if (st >= 0xF8u)
        return 0;                        /* (real time goes on, inside a SysEx too) */
    if (st == 0xF0u && (from & TO_BLE)) {
        lk.sx_on = 1u;
        lk.sx_bad = 0u;
        lk.sx_n = 0u;
        lk.sx_from = from;
    } else if (!lk.sx_on || !(st < 0x80u || st == 0xF7u))
        return lk.sx_on = 0u, 0;
    for (i = 0; i < 3u; i++) {
        uint32_t c = pkt >> (8u + 8u * i) & 0xFFu;
        if (lk.sx_n < sizeof lk.sx)
            lk.sx[lk.sx_n++] = (uint8_t)c;
        else
            lk.sx_bad = 1u;
        if (c == 0xF7u) {
            lk.sx_on = 0u;
            if (!lk.sx_bad)
                link_msg();
            break;
        }
    }
    return 1;
}
static void link_boot(void)              /* at the start: nothing asked, AUTO's first look soon */
{
    uint32_t id = link_id();
    lk.scanning = lk.was = lk.asked = lk.off = lk.here = lk.hosted = lk.peer = lk.pending = lk.sx_on = 0u;
    lk.name[0] = 0;
    lk.pick_t = plat_ms() - 6000u;
    lk.rnd = (id * 2654435761u) ^ plat_ms() ^ 0xA5A5u;
    link_turn_adv(500u + link_rand(1500u));
}
/* every frame: the turns (scan, advertise) while LINK is on screen (or AUTO looks for the last one), linking by
 * itself, the connect's patience, the hello, the link coming and going */
static void link_poll(void)
{
    uint32_t now = plat_ms();
    int st = plat_ble_device(), ready = !set.ble_off && plat_ble_state() == BLE_READY;
    int here = ui.page == PG_GLOBAL && ui.gpage == GP_LINK, hosted = plat_ble_linked();
    int busy = st == BLE_DEV_READY || st == BLE_DEV_CONNECTING || st == BLE_DEV_SEARCHING || hosted;
    int aut = 0;                       /* LINK is explicit; never reconnect without a fresh user action */
    int want;
    if (here && !lk.here) {              /* the page opened: linking by itself again, a scan first */
        lk.here_t = now;
        lk.off = 0u;
        lk.skip[0][0] = lk.skip[1][0] = lk.skip[2][0] = lk.skip[3][0] = 0;
        lk.ph_scan = 1u;
        lk.ph_t = now;
        lk.ph_len = LK_SCAN_MS;
    }
    lk.here = (uint8_t)here;
    if (!ready || busy) {                /* (no turns while linked, connecting or the radio not up: a scan soon
                                          * after) */
        link_turn_adv(busy ? 300u + link_rand(1200u) : 200u);
        want = 0;
    } else if (here || aut) {          /* keep alternating after discovery: two scanners must not
                                          * both stop advertising after finding one another */
        if (now - lk.ph_t >= lk.ph_len) {
            lk.ph_scan = (uint8_t)!lk.ph_scan;
            lk.ph_t = now;
            lk.ph_len = lk.ph_scan ? (here ? LK_SCAN_MS : 2000u)
                                   : here ? LK_ADV_MS + link_rand(LK_ADV_RND) : 5000u + link_rand(4000u);
        }
        want = lk.ph_scan;
    } else
        want = 0;
    if (want != (int)lk.scanning) {
        plat_ble_scan(want);
        lk.scanning = (uint8_t)want;
    }
    /* Discovery never connects on its own. The user chooses Link; the receiver approves. */
    st = plat_ble_device();
    if ((st == BLE_DEV_CONNECTING || st == BLE_DEV_SEARCHING) && lk.asked && now - lk.conn_t > lk.conn_len) {
        plat_ble_disconnect();           /* (it stopped advertising: it scans, or it went) */
        lk.asked = 0u;
        link_turn_adv(LK_ADV_MS + link_rand(LK_ADV_RND));   /* (it may connect to us meanwhile) */
        if (here)
            app_say("LINK", "NO ANSWER, LOOKING AGAIN");
        st = plat_ble_device();
    }
    if (st == BLE_DEV_READY && lk.was != BLE_DEV_READY) {   /* linked: said, remembered (AUTO's name), the hello */
        app_say("LINK", "WAITING FOR APPROVAL");
        lk.peer = 1u;
        lk.cen = 1u;
        lk.my_age = (uint16_t)link_age();
        lk.hello_t0 = now;
        lk.hello_t = now - LK_HELLO_MS;
        ui.redraw |= RG_BLOCKS;
    } else if (st != BLE_DEV_READY && lk.was == BLE_DEV_READY) {
        if (!lk.off)
            app_warn("LINK LOST", here ? "NOT HEARD, LOOKING AGAIN" : "NOT HEARD");
        if (lk.cen)
            lk.peer = 0u;
        ui.redraw |= RG_BLOCKS;
    } else if (st != lk.was)
        ui.redraw |= RG_BLOCKS;
    if (lk.pending && now - lk.pending_t > LK_HELLO_WAIT) {
        link_bye(TO_BLE_HOST); plat_ble_disconnect(); lk.pending = 0u; lk.off = 1u; lk.name[0] = 0;
        app_say("LINK", "REQUEST TIMED OUT"); ui.redraw |= RG_BLOCKS;
    }
    if (st == BLE_DEV_READY && lk.cen && lk.peer == 1u) {  /* our hello, until it's answered */
        if (now - lk.hello_t0 > LK_HELLO_WAIT) {
            lk.peer = 0u;
            if (lk.asked || (lk.here && !set.link_auto)) {
                link_skip(lk.name);      /* (found by the page: an FM-1 that isn't a CHOPPAH on LINK) */
                plat_ble_disconnect();
                link_turn_adv(LK_ADV_MS);
                app_say("NOT LINKED", "NO CHOPPAH ANSWERED");
            }
        } else if (now - lk.hello_t >= LK_HELLO_MS) {
            lk.hello_t = now;
            link_hello(0u, TO_BLE_DEV);
        }
    }
    if (st != BLE_DEV_READY && st != BLE_DEV_CONNECTING && st != BLE_DEV_SEARCHING)
        lk.asked = 0u;
    if (!hosted && lk.hosted && !lk.cen && (lk.peer || lk.pending)) {
        lk.peer = 0u; lk.pending = 0u;
        if (!lk.off)
            app_warn("LINK LOST", here ? "NOT HEARD, LOOKING AGAIN" : "NOT HEARD");
        ui.redraw |= RG_BLOCKS;
    }
    if (hosted != (int)lk.hosted)
        ui.redraw |= RG_BLOCKS, foot_dirty = 1u;
    lk.hosted = (uint8_t)hosted;
    if (st != lk.was)
        foot_dirty = 1u;
    lk.was = (uint8_t)st;
    if (here && lk.scanning) {           /* (the list as it fills, K1's count with it) */
        static uint8_t n_was;
        uint32_t n = link_found();
        ui.redraw |= RG_BLOCKS;
        if (n != n_was) {
            n_was = (uint8_t)n;
            foot_dirty = 1u;
        }
    }
}
static int link_up(void)                 /* linked to another (as the one that connected, or connected to by one) */
{
    return (plat_ble_device() == BLE_DEV_READY && lk.peer == 2u && lk.cen) ||
           (lk.peer == 2u && !lk.cen && plat_ble_linked());
}
static void link_value(int i, char *t)
{
    if (i == 0) {
        uint32_t n = link_found();
        if (!n)
            text_cat(t, "-");
        else {
            int_text((int32_t)(lk.row % n) + 1, t);
            int_cat(t, "/", (int32_t)n);
        }
    } else if (i == 1)
        text_cat(t, link_up() ? "LINKED" : plat_ble_device() == BLE_DEV_CONNECTING
                    || plat_ble_device() == BLE_DEV_SEARCHING ? "WAIT" : lk.off ? "OFF" : "AUTO");
    else if (i == 2)
        text_cat(t, LINK_ROLE[link_role()]);
    else
        text_cat(t, set.link_auto ? "ON" : "OFF");
}
static void link_turn(int i, int32_t d) { (void)i; (void)d; }
static uint32_t link_input(uint32_t bdn)
{
    uint32_t i, n; char nm[21];
    if (bdn & (1u << B_ENV)) {
        int on = plat_usb_host_state() != USBH_OFF;
        plat_usb_host(!on);
        app_say("USB MIDI", on ? "HOST DISABLED" : "HOST SEARCHING");
        ui.redraw |= RG_BLOCKS;
        return 1u << B_ENV;
    }
    if (lk.pending) {
        if (bdn & (1u << B_SEL)) {
            lk.pending = 0u; link_hello(1u, TO_BLE_HOST);
            link_agree(lk.pending_age, lk.pending_id, lk.pending_fl);
            app_say("LINKED", lk.name); ui.redraw |= RG_BLOCKS; return 1u << B_SEL;
        }
        if (bdn & (1u << B_HOME)) {
            link_bye(TO_BLE_HOST); plat_ble_disconnect(); lk.pending = 0u; lk.off = 1u; lk.name[0] = 0;
            app_say("LINK", "DECLINED"); ui.redraw |= RG_BLOCKS; return 1u << B_HOME;
        }
        return 0u;
    }
    if (!(bdn & (1u << B_SEL))) return 0u;
    if (link_up()) {
        link_bye(lk.cen ? TO_BLE_DEV : TO_BLE_HOST);
        plat_ble_disconnect(); lk.peer = lk.pending = 0u; lk.off = 1u;
        app_say("LINK", "DISCONNECTED"); ui.redraw |= RG_BLOCKS; return 1u << B_SEL;
    }
    if (set.ble_off) { app_warn("LINK", "BLUETOOTH IS OFF"); return 1u << B_SEL; }
    if (plat_ble_linked()) { app_warn("LINK", "BLUETOOTH IS IN USE"); return 1u << B_SEL; }
    n = link_found();
    for (i = 0; i < n; i++) {
        nm[0] = 0;
        if (plat_ble_found((int)i, nm, 0) && text_same(nm, "FM-1 ", 5u) && nm[5] && !link_skipped(nm)) {
            lk.off = 0u; link_connect(i, 1u); ui.redraw |= RG_BLOCKS; return 1u << B_SEL;
        }
    }
    lk.off = 0u; lk.ph_scan = 1u; lk.ph_t = plat_ms(); lk.ph_len = LK_SCAN_MS;
    app_say("LINK", "LOOKING FOR CHOPPAHS"); ui.redraw |= RG_BLOCKS; return 1u << B_SEL;
}
static int sys_usb(void) { return !!(ui.btn & 1u << B_SEL); }   /* SYSTEM's SEL + K3: USB AUDIO (K3: SPLIT VIEW) */
#if CH_MIDI_IN
static int chan_in(void) { return !!(ui.btn & 1u << B_SEL); }   /* CHANNEL's SEL + K2..K4: what comes in */
static const char *const MI_NAME[3] = {"NOTES IN", "CC IN", "PC IN"};
#else
#define chan_in() 0
#endif
static void global_value(int i, char *t)
{
    t[0] = 0;
    if (ui.gpage == GP_PACK) {
        arp_pack_knob_value((uint32_t)i, t);
        return;
    }
    if (ui.gpage == GP_LINK) {
        link_value(i, t);
        return;
    }
    if (ui.gpage == GP_SYS) {            /* SYSTEM: PITCH RANGE, DEBUG, SPLIT VIEW (SEL: USB AUDIO), RESET ALL */
        if (i == 0)
            pitch_range_text(t);
        else if (i == 1)
            text_cat(t, set.play_rsv[0] ? "ON" : "OFF");
        else if (i == 2 && sys_usb())
            text_cat(t, set.usb_audio_fixed == 1u ? "FIXED" : "MASTER");   /* (the foot holds 60 px: the body says FOLLOW) */
        else if (i == 2 && sv_choice())
            text_cat(t, sv_look() == SV_ROADS ? "INTERCHG" : SV_NAME[sv_look()]);   /* (its column's room) */
        else if (i == 3)
            text_cat(t, ui.reset_t && plat_ms() - ui.reset_t < 3000u ? "AGAIN!" : "TURN 2X");
        return;
    }
    if (ui.gpage == GP_VOICES) {         /* VOICES (docs/PRD_LAYER.md LY-053): the voices the layer may use, the hold */
        if (i == 0)
            int_text(set.ly_lv ? set.ly_lv : 1, t);
        else if (i == 1)
            int_text(set.ly_sv ? set.ly_sv : 3, t);
        else if (i == 2) {
            int_text((set.ly_hold ? set.ly_hold : 25) * 10, t);
            text_cat(t, " MS");
        }
        return;
    }
    if (ui.gpage == GP_CHAN) {           /* CHANNEL: in (and out), and what goes out */
        if (i == 0) {
            if (set.midi_ch)
                int_text(set.midi_ch, t);
            else
                text_cat(t, "OMNI");
        } else
            text_cat(t, (chan_in() ? ~(uint32_t)set.midi_in_off : set.midi_out) >> (i - 1) & 1u ? "ON" : "OFF");
        return;
    }
    if (ui.gpage == GP_PITCH) {          /* the pitch: speed, keep length or resample, the grains, the snap */
        if (i == 0)
            text_cat(t, pitch_mode_short());
        else if (i == 2)
            text_cat(t, SNAP_SHORT[snap_index()]);
        return;
    }
    text_cat(t, i == 0 ? (!set.clk_in ? "OFF" : set.clk_x2 ? "FOLLOW X2" : "FOLLOW") : i == 1 ? (set.clk_out ? "ON" : "OFF")
                : i == 2 ? (set.ble_off ? "OFF" : "ON") : MIDI_TO_NAME[set.midi_to % 3u]);
}

static void global_turn(int i, int32_t d)
{
    static const char *const NAME[4] = {"CLOCK IN", "CLOCK OUT", "BLUETOOTH", "MIDI TO"};
    char t[16];
    if (ui.gpage == GP_PACK) {
        arp_pack_knob_turn((uint32_t)i, d);
        return;
    }
    if (ui.gpage == GP_LINK) {
        link_turn(i, d);
        return;
    }
    if (ui.gpage == GP_SYS) {
        if (i == 0) {                    /* K1 cycles +/-12, 24, 36, 48 semitones */
            set.pitch_range = (uint8_t)clamp((int32_t)(set.pitch_range < 4u ? set.pitch_range : 0u) + (d > 0 ? 1 : -1), 0, 3);
            set.pitch = (int8_t)clamp((int32_t)set.pitch, -(int32_t)pitch_range_limit(), (int32_t)pitch_range_limit());
            pitch_range_text(t);
            app_say("PITCH RANGE", t);
            ui.redraw |= RG_BLOCKS;
            changed();
            return;
        }
        if (i == 1) {                    /* K2 toggles the lightweight live header telemetry */
            set.play_rsv[0] = (uint8_t)!set.play_rsv[0];
            app_say("DEBUG MODE", set.play_rsv[0] ? "ON" : "OFF");
            ui.redraw |= RG_HEAD | RG_BLOCKS;
            changed();
            return;
        }
        if (i == 2 && sys_usb()) {       /* SEL + K3: the USB recording before or after MASTER */
            set.usb_audio_fixed = (uint8_t)(d > 0);
            app_say("USB AUDIO", set.usb_audio_fixed ? "FIXED" : "FOLLOW MASTER");
            ui.redraw |= RG_BLOCKS;
            changed();
            return;
        }
        if (i == 2 && sv_choice()) {     /* K3, once INTERCHANGE is unlocked: CLASSIC, SPLIT, INTERCHANGE */
            set.split_look = (uint8_t)clamp((int32_t)sv_look() - (d > 0 ? 1 : -1), 0, SV_N - 1);
            app_say("SPLIT VIEW", SV_NAME[sv_look()]);
            changed();
            return;
        }
        /* K4: a turn asks, a second within 3 s clears. */
        if (i != 3)
            return;
        if (ui.reset_t && plat_ms() - ui.reset_t < 3000u) {
            ui.reset_t = 0u;
            reset_all();
        } else {
            ui.reset_t = plat_ms() | 1u;
            app_warn("RESET ALL?", "TURN K4 AGAIN");
        }
        ui.redraw |= RG_BLOCKS;
        foot_dirty = 1u;
        return;
    }
    if (ui.gpage == GP_VOICES) {         /* K1 loop voices 1..2, K2 shot voices 1..4, K3 a loop key's hold */
        if (i == 0)
            set.ly_lv = (uint8_t)clamp((int32_t)(set.ly_lv ? set.ly_lv : 1u) + (d > 0 ? 1 : -1), 1, BRK_LY_LV);
        else if (i == 1)
            set.ly_sv = (uint8_t)clamp((int32_t)(set.ly_sv ? set.ly_sv : 3u) + (d > 0 ? 1 : -1), 1, BRK_LY_SV);
        else if (i == 2)
            set.ly_hold = (uint8_t)clamp((int32_t)(set.ly_hold ? set.ly_hold : 25u) + d * 5, 10, 60);
        else
            return;
        brk_ly_voices_ctx(ch_engine, set.ly_lv, set.ly_sv);
        global_value(i, t);
        app_say(i == 0 ? "LOOP VOICES" : i == 1 ? "SHOT VOICES" : "HOLD", t);
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    if (ui.gpage == GP_CHAN) {           /* K1 the channel (OMNI, 1..16), K2..K4 notes, CC, program changes out (SEL: in) */
#if CH_MIDI_IN
        if (i && chan_in())
            midi_in_set(1u << (i - 1), d > 0);
        else
#endif
        if (i == 0)
            set.midi_ch = (uint8_t)clamp((int32_t)set.midi_ch + d, 0, 16);
        else if (d > 0)
            set.midi_out |= (uint8_t)(1u << (i - 1));
        else
            set.midi_out &= (uint8_t)~(1u << (i - 1));
        global_value(i, t);
#if CH_MIDI_IN
        app_say(!i ? "CHANNEL" : chan_in() ? MI_NAME[i - 1] : MO_NAME[i - 1], t);
#else
        app_say(i ? MO_NAME[i - 1] : "CHANNEL", t);
#endif
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    if (ui.gpage == GP_PITCH) {
        if (i == 0)                          /* SPEED -> KEEP LENGTH -> RESAMPLE -> SPEED */
            set.pitch_keep = d > 0 ? (set.pitch_keep == 1u ? 3u : set.pitch_keep == 3u ? 2u : 1u)
                                   : (set.pitch_keep == 1u ? 2u : set.pitch_keep == 2u ? 3u : 1u);
        else if (i == 2)
            set.snap = (uint8_t)(clamp((int32_t)snap_index() + (d > 0 ? 1 : -1), 0, SNAPS - 1) + 1);
        else
            return;
        global_value(i, t);
        app_say(i == 0 ? "PITCH" : "SNAP", i == 2 ? SNAP_NAME[snap_index()] : pitch_mode_name());
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    if (i == 0) {                        /* OFF, FOLLOW, FOLLOW X2 (PRD M-008: x2 on the next tempo learnt) */
#if CH_X2_CC
        x2_ask = 0u;
#endif
        int32_t at = clamp((set.clk_in ? 1 + (int32_t)set.clk_x2 : 0) + (d > 0 ? 1 : -1), 0, 2);
        if (at)
            set.clk_x2 = at == 2;
        set.clk_in = at > 0;
        if (!set.clk_in) {               /* the tempo is the knob's again */
            ext.i = ext.n = 0u;
            ext.run = 0u;
            ext.bpm = 0.0f;
        }
    } else if (i == 1)
        set.clk_out = d > 0;
    else if (i == 2) {
        uint8_t off = d < 0;
        if (off != set.ble_off) {
            set.ble_off = off;
            plat_ble_enable(!off);       /* off ends the link and stops advertising */
        }
    } else
        set.midi_to = (uint8_t)clamp((int32_t)set.midi_to + (d > 0 ? 1 : -1), 0, 2);
    global_value(i, t);
    app_say(NAME[i], t);
    ui.redraw |= RG_BLOCKS;
    changed();
}

#if CH_X2_CC
/* CC 45: FOLLOW X2 or FOLLOW, no menu. A running clock's: on its next bar; else at once. X2 turns CLOCK IN on too, but
 * never on a LINK's lead (it would follow its own follower) */
static void link_x2(uint32_t v)
{
    uint8_t x2 = v >= 64u;
    if (!set.clk_in) {
        if (!x2 || (link_up() && link_role() == LR_LEAD))
            return;
        set.clk_in = 1u;
    } else if (x2 == set.clk_x2) {
        x2_ask = 0u;                     /* (one that waited is taken back) */
        return;
    }
    if (x2_ask == 1u + x2)
        return;
    x2_ask = (uint8_t)(1u + x2);
    if (!ext.run || plat_ms() - ext.last > 250u)
        x2_go();
    app_say("CLOCK IN", x2 ? "FOLLOW X2" : "FOLLOW");
    ui.redraw |= RG_BLOCKS;
    foot_dirty = 1u;
}
#endif
static void midi_time_text(uint32_t ms, char *out)
{
    uint32_t sec = ms / 1000u, min = ms / 60000u;
    char part[12];
    sec %= 60u;
    out[0] = 0;
    int_text((int32_t)min, part);
    text_cat(out, part);
    text_cat(out, ":");
    if (sec < 10u) text_cat(out, "0");
    int_text((int32_t)sec, part);
    text_cat(out, part);
}

/* --------------------------------------------------- the GLOBAL page's accordion --- */
/* (7 Dec 2026) GLOBAL is an accordion, as FX and the LFO MIXER: CONNECT, PLAY, SYSTEM are sections one under another
 * in the content area (44..191, no waveform), the one SELECT is in open, the others a line each with what they hold at
 * a glance. PACK takes that content area for the pack accordion.
 *   CONNECT  MIDI (the ports, the clock in and out), CHANNEL (the channel, what goes out, the map), LINK (another
 *            CHOPPAH over Bluetooth)
 *   PLAY     PITCH (speed or keep length, the grain, the snap), VOICES (the layer's voices, a loop key's hold)
 *   SYSTEM   RESET ALL, the version, this FM-1's name, the bars it has played
 *   PACK     the pack pages and settings (full-screen accordion)
 * SELECT walks the parts in that order (stopping at the ends); GLO again opens the next section. The open part's
 * body is a live picture of it (ports lit as MIDI passes, the clock's beat, the link); the foot carries the settings,
 * so the body doesn't say them again. (GROOVE left: its swing is the LFO MIXER's GROOVE.) */
/* CH_GLO_TABS (23 Dec 2026, H-009a): the same sections and parts as tabs. The sections are the row under the header
 * (glo_tabs, from draw_tabs), the open one's parts a line of their own (glo_parts), the body all the rest: 131 rows, or
 * SYSTEM's 148. GT(tabs, accordion) is a row's place in either. */
#if CH_GLO_TABS
#define GT(t, a) (t)
#define GP_H 17                          /* the parts' line */
#else
#define GT(t, a) (a)
#endif
#define GS_H 15                          /* a section's line */
#define GS_BODY 103                      /* the open section's body: 148 - three lines */
static void version_text(char *t);      /* (ui/screen.c) */
static const char *const GPART[GPARTS] = {"MIDI", "PITCH", "CHANNEL", "VOICES", "SYSTEM", "LINK", "PACK"};
static const char *const GSEC_NAME[GSECS] = {"CONNECT", "PLAY", "SYSTEM", "PACK"};
static const uint8_t G_ORDER[GPARTS] = {GP_MIDI, GP_CHAN, GP_LINK, GP_PITCH, GP_VOICES, GP_SYS, GP_PACK};
static const uint8_t G_SEC_AT[GSECS + 1u] = {0u, 3u, 5u, 6u, 7u}; /* each section's first place in G_ORDER */
static uint32_t g_pos(uint32_t g)        /* part g's place in SELECT's order */
{
    uint32_t i;
    for (i = 0; i < GPARTS; i++)
        if (G_ORDER[i] == g)
            return i;
    return 0u;
}
static uint32_t g_sec(uint32_t g)        /* the section part g is in */
{
    uint32_t p = g_pos(g), s = 0;
    while (s + 1u < GSECS && p >= G_SEC_AT[s + 1u])
        s++;
    return s;
}
static int port_busy(uint32_t p, int out) { return plat_midi_ago((int)p, out) < 300u; }
static int port_to(uint32_t p)           /* MIDI TO sends there */
{
    return p == PORT_USB ? set.midi_to != 2u : p == PORT_BLE ? set.midi_to != 1u && !set.ble_off : 0;
}
static void glo_dot(int32_t x, int32_t y, int on) { cv_rect(x, y, 5, 5, on ? C_HI : C_LINE); }
/* the four beats of the bar, the one sounding lit (the clock's pulse: playing, or following one) */
static void glo_beats(int32_t x, int32_t y, const brk_status_t *st, int live)
{
    uint32_t i, b = (st->step >> 2) & 3u;
    for (i = 0; i < 4u; i++)
        cv_rect(x + (int32_t)i * 9, y, 6, 6, live && st->playing && i == b ? C_HI : live ? C_GRAY : C_LINE);
}
#if CH_GLO_TABS
static void glo_mid(int32_t x, int32_t w, int32_t y, const char *s, uint16_t c)   /* s in the middle of w */
{
    cv_text(x + (w - text_w(&FONT_T, s)) / 2, y, &FONT_T, s, c);
}
static void glo_right(int32_t y, const char *s, uint16_t c) { cv_text(234 - text_w(&FONT_T, s), y, &FONT_T, s, c); }
static void glo_tabs(int32_t x)          /* the four sections, x to the right edge */
{
    int32_t w = (238 - x) / (int32_t)GSECS;
    uint32_t s, open = g_sec(ui.gpage);
    for (s = 0; s < GSECS; s++, x += w) {
        cv_rect(x, 0, w - 2, 13, s == open ? C_HI : C_BLOCK);
        glo_mid(x, w - 2, 1, GSEC_NAME[s], s == open ? C_BLACK : C_GRAY);
    }
}
static int glo_parts(uint32_t s)         /* the open section's parts, the one shown underlined (none: it has only one) */
{
    uint32_t i, n = (uint32_t)G_SEC_AT[s + 1u] - G_SEC_AT[s];
    int32_t w = 240 / (int32_t)n;
    if (n < 2u)
        return 0;
    cv_rect(0, GP_H - 2, 240, 1, C_LINE);
    for (i = 0; i < n; i++) {
        uint32_t g = G_ORDER[G_SEC_AT[s] + i];
        glo_mid((int32_t)i * w, w, 1, GPART[g], g == ui.gpage ? C_WHITE : C_GRAY);
        if (g == ui.gpage)
            cv_rect((int32_t)i * w, GP_H - 3, w, 2, C_HI);
    }
    return 1;
}
#else
/* a closed section's line: what it holds at a glance, from its right */
static void glo_summary(uint32_t s, int32_t y)
{
    static const char *const PN[NPORTS] = {"USB", "BT", "TRS"};
    char t[24], v[12];
    int32_t x = 234;
    uint32_t p;
    t[0] = 0;
    if (s == 0u) {                       /* CONNECT: the ports, lit as MIDI passes; linked, following */
        for (p = NPORTS; p-- > 0u;) {
            int lit = port_busy(p, 0) || (p != PORT_TRS && port_busy(p, 1));
            x -= text_w(&FONT_T, PN[p]);
            cv_text(x, y + 1, &FONT_T, PN[p], p == PORT_BLE && set.ble_off ? C_LINE : lit ? C_WHITE : C_DIM);
            x -= 7;
            glo_dot(x, y + 5, lit);
            x -= 8;
        }
        if (link_up())
            text_cat(t, "LINKED");
        else if (ext_active())
            text_cat(t, "FOLLOWING");
        cv_text(x - text_w(&FONT_T, t), y + 1, &FONT_T, t, C_HI);
        return;
    }
    if (s == 1u) {                       /* PLAY: the mode, the pitch now */
        text_cat(t, pitch_resamples() ? "RESAMPLE  " : pitch_keeps() ? "KEEP LEN  " : "SPEED  ");
        if (set.pitch > 0)
            text_cat(t, "+");
        int_text(set.pitch, v);
        text_cat(t, v);
        text_cat(t, " ST");
    } else
        version_text(t);
    cv_text(x - text_w(&FONT_T, t), y + 1, &FONT_T, t, C_GRAY);
}
static void glo_head(uint32_t s, int32_t y, int open)
{
    cv_rect(0, y, 240, GS_H, open ? C_BLOCK : C_BLACK);
    if (open)
        cv_rect(0, y, 2, GS_H, C_HI);
    cv_text(7, y + 1, &FONT_T, GSEC_NAME[s], open ? C_HI : C_GRAY);
    if (open && (uint32_t)G_SEC_AT[s + 1u] - G_SEC_AT[s] > 1u) {   /* its parts, the open one lit */
        int32_t x = 236;
        uint32_t i;
        for (i = G_SEC_AT[s + 1u]; i-- > G_SEC_AT[s];) {
            uint32_t g = G_ORDER[i], on = g == ui.gpage;
            int32_t w = text_w(&FONT_T, GPART[g]) + 8;
            x -= w;
            if (on)
                cv_rect(x, y + 1, w, 13, C_HI);
            cv_text(x + 4, y + 1, &FONT_T, GPART[g], on ? C_BLACK : C_GRAY);
            x -= 3;
        }
    } else if (!open)
        glo_summary(s, y);
    cv_rect(0, y + GS_H - 1, 240, 1, C_LINE);
}
#endif

/* CONNECT > MIDI: a tile a port (an amber edge: MIDI TO sends there; its IN and OUT lit as MIDI passes), the clock
 * in and out with the bar's beats, the pack's MIDI arrangement when it has one */
static void glo_midi(const brk_status_t *st, int32_t y)
{
    static const char *const PORT_NAME[NPORTS] = {"USB", "BT", "TRS"};
    int bs = plat_ble_state();
    char t[40], v[16];
    uint32_t p;
    for (p = 0; p < NPORTS; p++) {
        int32_t x = 6 + (int32_t)p * 78, yt = y + GT(8, 6);
        int off = p == PORT_BLE && set.ble_off;
        const char *say = "";
        cv_rect(x, yt, 72, GT(44, 38), C_BLOCK);
        if (port_to(p))
            cv_rect(x, yt, 72, 2, C_HI);
        cv_text(x + 5, yt + 4, &FONT_T, PORT_NAME[p], off ? C_DIM : C_WHITE);
        if (p == PORT_BLE)
            say = set.ble_off ? "OFF" : bs == BLE_STARTING ? "STARTING" : bs == BLE_FAILED ? "FAILED"
                  : plat_ble_connected() ? "COMPUTER" : plat_ble_linked() ? "PAIRING" : link_up() ? "LINKED"
                  : "READY";
        cv_text(x + 67 - text_w(&FONT_T, say), yt + 4, &FONT_T, say,
                p == PORT_BLE && (plat_ble_connected() || link_up()) ? C_HI : C_GRAY);
        cv_text(x + 5, yt + GT(26, 22), &FONT_T, "IN", C_GRAY);
        glo_dot(x + 19, yt + GT(30, 26), port_busy(p, 0));
        if (p != PORT_TRS) {
            cv_text(x + 34, yt + GT(26, 22), &FONT_T, "OUT", C_GRAY);
            glo_dot(x + 56, yt + GT(30, 26), port_busy(p, 1));
        }
    }
    /* the clock: IN what it follows, OUT where it goes; the bar's beats beside each, while live */
    cv_text(6, y + GT(63, 54), &FONT_T, "CLOCK IN", C_GRAY);
    t[0] = 0;
    if (!set.clk_in)
        text_cat(t, "OFF");
    else if (!ext_active())
        text_cat(t, "WAITING");
    else {                               /* (TAP shows EXT while an outside clock leads) */
        text_cat(t, "FROM ");
        text_cat(t, ext.port % NPORTS == PORT_BLE ? "BT" : ext.port % NPORTS == PORT_TRS ? "TRS" : "USB");
        text_cat(t, set.clk_x2 ? " X2" : "");
    }
    cv_text(68, y + GT(63, 54), &FONT_T, t, ext_active() ? C_HI : set.clk_in ? C_WHITE : C_DIM);
    glo_beats(202, y + GT(67, 58), st, ext_active());
    cv_text(6, y + GT(82, 70), &FONT_T, "CLOCK OUT", C_GRAY);
    t[0] = 0;
    if (!set.clk_out)
        text_cat(t, "OFF");
    else {                               /* (following a clock: not back to where it comes from) */
        uint32_t d = clock_dest();
        text_cat(t, (d & TO_USB) && (d & TO_BLE) ? "USB + BT" : d & TO_USB ? "USB" : d & TO_BLE ? "BT" : "NONE");
        if (!st->playing)
            text_cat(t, "  ON PLAY");
    }
    cv_text(68, y + GT(82, 70), &FONT_T, t, set.clk_out && st->playing ? C_HI : set.clk_out ? C_WHITE : C_DIM);
    glo_beats(202, y + GT(86, 74), st, set.clk_out);
    if (pk_midi || pk_midi_invalid) {    /* the pack's MIDI arrangement: its state, how far */
        uint32_t count = pk_midi && pk_midi_len >= 16u ? rd32le(pk_midi + 4u) : 0u;
        uint32_t duration = pk_midi && pk_midi_len >= 16u ? rd32le(pk_midi + 8u) : 0u;
        uint32_t shown = midi_run ? plat_ms() - midi_start : midi_done ? duration : 0u;
        int looping = pk_midi && (rd16le(pk_midi + 2u) & 1u);
        char tm[12];
        if (looping && duration)
            shown %= duration;
        if (shown > duration)
            shown = duration;
        cv_rect(6, y + GT(103, 84), 228, 1, C_LINE);
        cv_text(6, y + GT(108, 87), &FONT_T, "PACK MIDI", C_GRAY);
        cv_text(68, y + GT(108, 87), &FONT_T, pk_midi_invalid ? "CAN'T BE READ" : midi_done ? "DONE" : midi_run
                ? (looping ? "LOOP" : "PLAYING") : "READY", midi_run ? C_HI : C_WHITE);
        if (pk_midi) {
            t[0] = 0;
            int_text((int32_t)midi_ev, v);
            text_cat(t, v);
            text_cat(t, "/");
            int_text((int32_t)count, v);
            text_cat(t, v);
            text_cat(t, "  ");
            midi_time_text(shown, tm);
            text_cat(t, tm);
            text_cat(t, "/");
            midi_time_text(duration, tm);
            text_cat(t, tm);
            cv_text(234 - text_w(&FONT_T, t), y + GT(108, 87), &FONT_T, t, C_GRAY);
        }
        if (pk_midi && duration) {       /* how far (in 32 bits: the device has no 64-bit division) */
            uint32_t pct = shown >= duration ? 100u : duration > 40000000u ? shown / (duration / 100u)
                           : shown * 100u / duration;
            cv_rect(6, y + GT(125, 100), (int32_t)(228u * pct / 100u), 2, C_HI);
        }
    }
}

/* CONNECT > CHANNEL: the MIDI map, a row a kind (lit: K2..K4 send it out), dim when it is ignored coming in
 * (SEL + K2..K4) */
static void glo_map(int32_t x, int32_t y, const char *num, const char *what, int in)
{
    x = cv_text(x, y, &FONT_T, num, in ? C_WHITE : C_LINE);
    cv_text(x + 4, y, &FONT_T, what, in ? C_GRAY : C_LINE);
}
static void glo_chan(int32_t y)
{
    uint32_t k;
#if CH_MIDI_IN
    uint32_t in = ~(uint32_t)set.midi_in_off & 7u, lit = set.midi_out;
#else
    uint32_t in = 7u, lit = set.midi_out;
#endif
    int n = (int)(in & MO_NOTES), c = (int)(in & MO_CC), p = (int)(in & MO_PC);
    for (k = 0; k < 3u; k++) {
        static const int32_t YK[3] = {GT(10, 6), GT(50, 38), GT(76, 58)};
        int32_t yk = y + YK[k];
        int on = lit >> k & 1u;
        if (on)
            cv_rect(6, yk, 44, 13, C_HI);
        else
            cv_frame(6, yk, 44, 13, C_LINE);
        cv_text(6 + (44 - text_w(&FONT_T, MO_NAME[k])) / 2, yk, &FONT_T, MO_NAME[k], on ? C_BLACK : C_GRAY);
    }
    glo_map(60, y + GT(10, 6), "48-63", "SLICES", n);
    glo_map(148, y + GT(10, 6), "64-74", "PADS", n);
    glo_map(60, y + GT(26, 20), "24-35", "BREAKS", n);
    glo_map(148, y + GT(26, 20), "36 38 42 39", "K S H P", n);
    glo_map(60, y + GT(50, 38), "20-23", "K1-K4", c);
    glo_map(148, y + GT(50, 38), "24-39", "FX SLOTS", c);
    glo_map(60, y + GT(76, 58), "0-15", "PATTERN", p);
    glo_map(148, y + GT(76, 58), "16-31", "BREAK", p);
    cv_rect(6, y + GT(100, 80), 228, 1, C_LINE);
    cv_text(6, y + GT(108, 85), &FONT_T, !in ? (set.clk_in ? "SYNC ONLY: CLOCK, START, STOP" : "NOTHING IN: CLOCK IN IS OFF") : set.midi_ch ? "IN AND OUT ON THIS CHANNEL ONLY"
            : "OMNI: IN ON ANY CHANNEL, OUT ON 1", in ? C_DIM : C_WHITE);
#if CH_MIDI_IN
    cv_text(234 - text_w(&FONT_T, "SEL: IN"), y + GT(108, 85), &FONT_T, "SEL: IN", C_GRAY);
#endif
}

/* USB LINK shares the existing MIDI transport: this unit is the host, the other remains a normal USB device.
 * The FM-1 does not source VBUS; use an externally powered USB-C host adapter/hub. */
static void glo_usb_link(int32_t y)
{
    int st = plat_usb_host_state();
    const char *state = st == USBH_CONNECTED ? "CONNECTED" : st == USBH_LOOKING ? "SEARCHING" : "OFF";
    const char *name = st == USBH_CONNECTED ? plat_usb_host_name() : "";
    cv_rect(6, y + GT(92, 82), 228, 1, C_LINE);
    cv_text(6, y + GT(98, 85), &FONT_T, "USB MIDI HOST", C_GRAY);
    cv_text(234 - text_w(&FONT_T, state), y + GT(98, 85), &FONT_T, state, st == USBH_CONNECTED ? C_HI : C_WHITE);
    cv_text(6, y + GT(113, 96), &FONT_T, name[0] ? name : "ENV: ON / OFF. NEEDS A POWERED ADAPTER",
            name[0] ? C_WHITE : C_DIM);
}

/* CONNECT > LINK: this FM-1 and the other, the link between them (amber: linked, the clock's way an arrow; dashes:
 * connecting; dots: looking), what the page is doing; while it isn't linked, the devices heard (K1's framed) */
static void glo_link(int32_t y)
{
    glo_usb_link(y);
    int st = plat_ble_device(), up = link_up(), conn = st == BLE_DEV_CONNECTING || st == BLE_DEV_SEARCHING ||
            (st == BLE_DEV_READY && lk.peer != 2u);
    uint32_t n = link_found(), now = plat_ms(); char other[24] = "";
    if (lk.pending) {
        cv_frame(18, y + 5, 204, 42, C_HI);
        cv_text(120 - text_w(&FONT_B, "LINK REQUEST") / 2, y + 12, &FONT_B, "LINK REQUEST", C_HI);
        cv_text(120 - text_w(&FONT_T, lk.name) / 2, y + 30, &FONT_T, lk.name, C_WHITE);
        cv_text(120 - text_w(&FONT_T, "SEL  APPROVE") / 2, y + 58, &FONT_T, "SEL  APPROVE", C_HI);
        cv_text(120 - text_w(&FONT_T, "HOME  DECLINE") / 2, y + 73, &FONT_T, "HOME  DECLINE", C_DIM); return;
    }
    if (up) {
        cv_frame(18, y + 5, 204, 42, C_HI); cv_rect(24, y + 12, 8, 8, C_HI);
        cv_text(40, y + 10, &FONT_B, "LINKED", C_HI);
        cv_text(40, y + 29, &FONT_T, lk.name[0] ? lk.name : "CHOPPAH", C_WHITE);
        cv_text(120 - text_w(&FONT_T, "SEL TO UNLINK") / 2, y + 62, &FONT_T, "SEL TO UNLINK", C_DIM); return;
    }
    if (conn) {
        cv_text(120 - text_w(&FONT_B, "CONNECTING") / 2, y + 12, &FONT_B, "CONNECTING", C_WHITE);
        cv_text(120 - text_w(&FONT_T, lk.name) / 2, y + 34, &FONT_T, lk.name, C_GRAY);
        for (int32_t x = 70; x < 170; x += 10)
            cv_rect(x, y + 58, 5, 3, (uint32_t)(x / 10) == now / 120u % 10u ? C_HI : C_LINE);
        return;
    }
    for (uint32_t i = 0; i < n; i++) {
        if (plat_ble_found((int)i, other, 0) && text_same(other, "FM-1 ", 5u) && other[5]) break;
        other[0] = 0;
    }
    if (other[0]) {
        cv_frame(18, y + 5, 204, 42, C_LINE); cv_rect(25, y + 17, 8, 8, C_HI);
        cv_text(42, y + 11, &FONT_B, other, C_WHITE); cv_text(42, y + 29, &FONT_T, "CHOPPAH NEARBY", C_DIM);
        cv_text(120 - text_w(&FONT_T, "PRESS SEL TO LINK") / 2, y + 63, &FONT_T, "PRESS SEL TO LINK", C_HI);
    } else {
        int found_none = now - lk.here_t > 5000u;
        const char *headline = found_none ? "NO CHOPPAHS FOUND" : "LOOKING FOR CHOPPAHS";
        cv_text(120 - text_w(&FONT_B, headline) / 2, y + 17, &FONT_B, headline, C_WHITE);
        for (int32_t x = 72; x < 168; x += 8) cv_rect(x, y + 43, 3, 3, (uint32_t)(x / 8) == now / 140u % 12u ? C_HI : C_LINE);
        const char *hint = found_none ? "SEL TO TRY AGAIN" : "KEEP LINK OPEN ON BOTH";
        cv_text(120 - text_w(&FONT_T, hint) / 2, y + 67, &FONT_T, hint, found_none ? C_HI : C_DIM);
    }
}

/* PLAY > PITCH: the pitch now, a slice as it plays against as it was (SPEED: shorter or longer; KEEP LENGTH and
 * RESAMPLE: as long, in grains), where a key lands over four slices (the snap) */
static void glo_pitch(int32_t y)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    float sps = key_sps(b), ratio = pitch_keeps() ? 1.0f : brk_exp2f((float)set.pitch * (-1.0f / 12.0f));
    float slice_ms = 150000.0f * sps / (float)(set.tempo_x10 ? set.tempo_x10 : APP_DEFAULT_TEMPO_X10);
    int32_t w = (int32_t)(120.0f * ratio + 0.5f), x, g;
    uint32_t sn = snap_index(), k;
    char t[24], v[12];
    t[0] = 0;
    if (set.pitch > 0)
        text_cat(t, "+");
    int_text(set.pitch, v);
    text_cat(t, v);
    x = cv_text2(6, y + GT(10, 6), &FONT_B, t, set.pitch ? C_HI : C_WHITE);
    cv_text(x + 4, y + GT(26, 22), &FONT_T, "ST", C_GRAY);
    cv_text(6, y + GT(46, 40), &FONT_T, "OCT- / OCT+", C_DIM);
    w = w < 6 ? 6 : w > 138 ? 138 : w;
    cv_frame(96, y + GT(14, 10), 120, 9, C_LINE);  /* the slice as it was */
    cv_rect(96, y + GT(28, 24), w, 9, C_HI);       /* as it plays */
    if (pitch_keeps()) {                 /* its grains */
        g = (int32_t)(120.0f * (float)(set.grain_ms ? set.grain_ms : 30u) / (slice_ms > 1.0f ? slice_ms : 1.0f));
        if (g >= 3)
            for (x = 96 + g; x < 96 + w; x += g)
                cv_rect(x, y + GT(28, 24), 1, 9, C_BLACK);
    }
    cv_text(96, y + GT(46, 38), &FONT_T, pitch_resamples() ? "SAME PITCH AT ANY BPM" : pitch_keeps() ? "SAME LENGTH, IN GRAINS"
            : ratio < 1.0f ? "SHORTER" : ratio > 1.0f ? "LONGER" : "AS IT WAS", C_DIM);
    cv_rect(6, y + GT(70, 58), 228, 1, C_LINE);
    cv_text(6, y + GT(80, 64), &FONT_T, "SNAP", C_GRAY);
    for (k = 0; k <= 4u; k++)            /* four slices, and where a key lands in them */
        cv_rect(60 + (int32_t)k * 43, y + GT(82, 66), 1, 16, C_GRAY);
    cv_rect(60, y + GT(98, 81), 173, 1, C_LINE);
    if (sn) {
        float step = SNAP_SL[sn] * 43.0f, at;
        for (at = 0.0f; at < 172.5f; at += step)
            cv_rect(60 + (int32_t)(at + 0.5f), y + GT(88, 72), 2, 6, C_HI);
        t[0] = 0;
        text_cat(t, "ON ");
        sixteenths_text(SNAP_SL[sn] * sps, v);
        text_cat(t, v);
    } else {
        t[0] = 0;
        text_cat(t, "WHERE YOU PLAY IT");
    }
    cv_text(60, y + GT(106, 86), &FONT_T, t, sn ? C_WHITE : C_DIM);
}

/* PLAY > VOICES: the layer's voices (lit: those it may use), a loop key's hold, and the audio's load they cost */
static void glo_bar(int32_t y, const char *name, uint32_t of, uint32_t max, const char *val, uint16_t c)
{
    int32_t w = (int32_t)(GT(140u, 160u) * (of > max ? max : of) / (max ? max : 1u));
    cv_text(6, y, &FONT_T, name, C_GRAY);
    cv_rect(60, y + 4, GT(140, 160), 5, C_BLOCK);
    cv_rect(60, y + 4, w, 5, c);
    cv_text(234 - text_w(&FONT_T, val), y, &FONT_T, val, C_WHITE);
}
static void glo_voices(int32_t y)
{
    uint32_t i, lv = set.ly_lv ? set.ly_lv : 1u, sv = set.ly_sv ? set.ly_sv : 3u, cpu = plat_cpu_pct();
    char t[12];
    cv_text(6, y + GT(12, 6), &FONT_T, "LOOPS", C_GRAY);
    for (i = 0; i < BRK_LY_LV; i++)
        if (i < lv)
            cv_rect(60 + (int32_t)i * 40, y + GT(12, 6), 36, 13, C_HI);
        else
            cv_frame(60 + (int32_t)i * 40, y + GT(12, 6), 36, 13, C_LINE);
    cv_text(6, y + GT(36, 26), &FONT_T, "SHOTS", C_GRAY);
    for (i = 0; i < BRK_LY_SV; i++)
        if (i < sv)
            cv_rect(60 + (int32_t)i * 40, y + GT(36, 26), 36, 13, C_HI);
        else
            cv_frame(60 + (int32_t)i * 40, y + GT(36, 26), 36, 13, C_LINE);
    global_value(2, t);
    glo_bar(y + GT(62, 48), "HOLD", (set.ly_hold ? set.ly_hold : 25u) - 10u, 50u, t, C_HI);
    cv_rect(6, y + GT(86, 68), 228, 1, C_LINE);
    int_text((int32_t)cpu, t);
    text_cat(t, "%");
    glo_bar(y + GT(98, 76), "LOAD", cpu, 100u, t, cpu >= 85u ? C_WHITE : C_GRAY);
}

/* SYSTEM's global pitch limit: the stored index is append-only and older saves default to +/-12. */
static uint32_t pitch_range_limit(void)
{
    static const uint8_t LIMIT[4] = {12u, 24u, 36u, 48u};
    return LIMIT[set.pitch_range < 4u ? set.pitch_range : 0u];
}
static void pitch_range_text(char *t)
{
    int_text((int32_t)pitch_range_limit(), t);
    text_cat(t, " ST");
}
/* SYSTEM: version, device identity, the bars it has played (R-11: counting as you watch), global pitch range and RESET
 * ALL (lit while it waits for K4 again). */
static uint8_t sys_cpu_peak;            /* audio-render peak since boot; separate from the hub's resettable sample */

#if CH_GLO_TABS
#define SYS_SEGS 24                      /* AUDIO LOAD's segments */
/* what this FM-1 has played, large; the break's waveform filling up on the way to the next unlock, the slice that sounds
 * white; then the audio's load. RESET ALL is the foot's until K4 asks: then the question takes the page. */
static void glo_reset_ask(uint32_t left)   /* left: of the 3 s, in ms */
{
    cv_rect(6, 8, 228, 132, C_BLOCK);
    cv_frame(6, 8, 228, 132, th_warn);
    cv_text2(120 - text2_w(&FONT_B, "RESET ALL?") / 2, 18, &FONT_B, "RESET ALL?", th_warn);
    glo_mid(0, 240, 56, "SETTINGS AND ALL 16 PATTERNS GO", C_WHITE);
    glo_mid(0, 240, 72, "YOUR PACK AND YOUR BARS STAY", C_GRAY);
    cv_rect(66, 98, 108, 17, th_warn);
    glo_mid(66, 108, 100, "TURN K4 AGAIN", C_BLACK);
    cv_rect(7, 136, (int32_t)(226u * left / 3000u), 3, th_warn);
}
static void glo_system(const brk_status_t *st)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    uint32_t i, cpu = plat_cpu_pct(), xruns = plat_xruns(), ago = plat_ms() - ui.reset_t, a = 0u, z = 0u, to = 240u;
    int battery = plat_battery();
    char t[24];
    int32_t x;
    if (cpu > sys_cpu_peak)
        sys_cpu_peak = (uint8_t)(cpu > 255u ? 255u : cpu);
    if (ui.reset_t && ago < 3000u) {
        glo_reset_ask(3000u - ago);
        return;
    }
    cv_text(6, 4, &FONT_T, "BARS PLAYED", C_GRAY);
    int_text((int32_t)bars.n, t);
    cv_text2(6, 15, &FONT_B, t, C_WHITE);
    version_text(t);
    glo_right(4, t, C_GRAY);
    if (battery == 4)
        glo_right(24, "USB POWER", C_GRAY);
    else if (battery >= 0) {             /* the battery's four states, a cell each */
        cv_frame(201, 25, 31, 13, C_GRAY);
        cv_rect(232, 29, 2, 5, C_GRAY);
        for (i = 0; i <= (uint32_t)battery && i < 4u; i++)
            cv_rect(203 + (int32_t)i * 7, 27, 6, 9, battery ? C_HI : th_warn);
    }
#if CH_UNLOCKS
    i = ul_next();
    if (i < UL_ROWS) {
        uint32_t from = i ? UL[i - 1u].bars : 0u;
        to = (bars.n - from) * 240u / (UL[i].bars + 1u - from);
        x = cv_text(6, 80, &FONT_T, "NEXT UNLOCK", C_GRAY);
        cv_text(x + 6, 80, &FONT_T, UL[i].name, C_HI);
        int_text((int32_t)(UL[i].bars + 1u - bars.n), t);
        text_cat(t, bars.n == UL[i].bars ? " BAR" : " BARS");
        glo_right(80, t, C_WHITE);
    } else
        cv_text(6, 80, &FONT_T, "ALL UNLOCKED", C_HI);
#endif
    if (st->playing && b && b->len && st->slice >= 0 && (uint32_t)st->slice < b->nslices) {
        a = b->slice[st->slice] * 240u / b->len;
        z = b->slice[st->slice + 1] * 240u / b->len;
    }
    for (i = 0; i < 240u; i++) {
        int32_t p = (int32_t)wave_px[i] * 14 / 24;
        if (i >= a && i < z)
            cv_rect((int32_t)i, 61 - p, 1, 2 * p + 1, C_WHITE);
        else
            wave_draw_col((int32_t)i, 61, 14, wave_px[i], wave_lo[i], wave_mid[i], wave_hi[i], 24u,
                          i < to ? WV_LIT : WV_GRAY);
    }
    cv_rect(6, 98, 228, 1, C_LINE);
    cv_text(6, 103, &FONT_T, "LOAD", C_GRAY);
    for (i = 0; i < SYS_SEGS; i++) {     /* now, lit; the highest since power-on, white */
        uint32_t on = cpu * SYS_SEGS > i * 100u, pk = sys_cpu_peak && i == (sys_cpu_peak > 99u ? 99u : sys_cpu_peak) * SYS_SEGS / 100u;
        cv_rect(38 + (int32_t)i * 7, 106, 5, 8, pk ? C_WHITE : on ? (cpu >= 90u ? th_warn : C_HI) : C_BLOCK);
    }
    int_text((int32_t)cpu, t);
    text_cat(t, "%");
    glo_right(103, t, cpu >= 90u ? th_warn : C_WHITE);
    x = cv_text(38, 117, &FONT_T, "PEAK", C_GRAY) + 5;
    int_text((int32_t)sys_cpu_peak, t);
    text_cat(t, "%");
    cv_text(x, 117, &FONT_T, t, sys_cpu_peak >= 90u ? th_warn : C_WHITE);
    x = cv_text(110, 117, &FONT_T, "XRUNS", C_GRAY) + 5;
    int_text((int32_t)xruns, t);
    cv_text(x, 117, &FONT_T, t, xruns ? th_warn : C_WHITE);
    x = cv_text(6, 133, &FONT_T, "USB AUDIO", C_GRAY);   /* (before or after the MASTER knob) */
    cv_text(x + 6, 133, &FONT_T, set.usb_audio_fixed == 1u ? "FIXED" : "FOLLOW MASTER", C_WHITE);
    glo_right(133, "SEL + K3", C_DIM);
}
static void glo_view(const brk_status_t *st)
{
    int32_t y = glo_parts(g_sec(ui.gpage)) ? GP_H : 0;
    switch (ui.gpage) {
    case GP_MIDI: glo_midi(st, y); break;
    case GP_CHAN: glo_chan(y); break;
    case GP_LINK: glo_link(y); break;
    case GP_PITCH: glo_pitch(y); break;
    case GP_VOICES: glo_voices(y); break;
    default: glo_system(st); break;
    }
}
#else
static void glo_system(int32_t y)
{
    int armed = ui.reset_t && plat_ms() - ui.reset_t < 3000u;
    int battery = plat_battery();
    uint32_t cpu = plat_cpu_pct(), xruns = plat_xruns();
    char t[24];
    int32_t x;
    if (cpu > sys_cpu_peak)
        sys_cpu_peak = (uint8_t)(cpu > 255u ? 255u : cpu);

    version_text(t);
    cv_text(6, y + 3, &FONT_T, "VERSION", C_GRAY);
    cv_text(234 - text_w(&FONT_T, t), y + 3, &FONT_T, t, C_WHITE);

    /* Three compact metric tiles: the battery API has four calibrated states, so mark its percentage as an estimate. */
    for (x = 0; x < 3; x++) {
        int32_t tx = 6 + x * 78;
        cv_rect(tx, y + 16, 72, 31, C_BLOCK);
        cv_rect(tx, y + 16, 72, 2, C_HI);
    }
    cv_text(11, y + 19, &FONT_XS, "BATTERY", C_GRAY);
    if (battery == 4)
        text_cpy(t, "USB", sizeof t);
    else if (battery < 0)
        text_cpy(t, "--", sizeof t);
    else {
        t[0] = '~';
        int_text(battery == 0 ? 25 : battery == 1 ? 50 : battery == 2 ? 75 : 100, t + 1);
        text_cat(t, "%");
    }
    cv_text(11, y + 29, &FONT_B, t, battery == 0 ? C_HI : C_WHITE);

    cv_text(89, y + 19, &FONT_XS, "AUDIO LOAD", C_GRAY);
    int_text((int32_t)cpu, t);
    text_cat(t, "%");
    cv_text(89, y + 29, &FONT_B, t, cpu >= 90u ? C_HI : C_WHITE);

    cv_text(167, y + 19, &FONT_XS, "PEAK LOAD", C_GRAY);
    int_text((int32_t)sys_cpu_peak, t);
    text_cat(t, "%");
    cv_text(167, y + 29, &FONT_B, t, sys_cpu_peak >= 90u ? C_HI : C_WHITE);

    /* Persistent usage counters remain visible beneath the live meters. */
#if CH_UNLOCKS
#define SYS_CNT_Y 49
#define SYS_CNT_H 13
#else
#define SYS_CNT_Y 52
#define SYS_CNT_H 20
#endif
    cv_rect(6, y + SYS_CNT_Y, 111, SYS_CNT_H, C_BLOCK);
    cv_text(11, y + SYS_CNT_Y + SYS_CNT_H / 2 - 5, &FONT_XS, "BARS PLAYED", C_GRAY);
    int_text((int32_t)bars.n, t);
    cv_text(111 - text_w(&FONT_T, t), y + SYS_CNT_Y + SYS_CNT_H / 2 - 7, &FONT_T, t, C_WHITE);
    cv_rect(123, y + SYS_CNT_Y, 111, SYS_CNT_H, C_BLOCK);
    cv_text(128, y + SYS_CNT_Y + SYS_CNT_H / 2 - 5, &FONT_XS, "XRUNS", C_GRAY);
    int_text((int32_t)xruns, t);
    cv_text(229 - text_w(&FONT_T, t), y + SYS_CNT_Y + SYS_CNT_H / 2 - 7, &FONT_T, t, xruns ? C_HI : C_WHITE);
#if CH_UNLOCKS
    {                                    /* what the bars open next (R-12), the way there filling its row */
        uint32_t i = ul_next(), from = i ? UL[i - 1u].bars : 0u;
        cv_rect(6, y + 63, 228, 13, C_BLOCK);
        if (i < UL_ROWS) {
            cv_rect(6, y + 63, (int32_t)((bars.n - from) * 228u / (UL[i].bars + 1u - from)), 13, rgb_mix(C_HI, C_BLACK, 176u));
            x = cv_text(11, y + 65, &FONT_XS, "NEXT UNLOCK", C_GRAY);
            cv_text(x + 6, y + 65, &FONT_XS, UL[i].name, C_HI);
            int_text((int32_t)(UL[i].bars + 1u - bars.n), t);
            text_cat(t, bars.n == UL[i].bars ? " BAR" : " BARS");
            cv_text(229 - text_w(&FONT_XS, t), y + 65, &FONT_XS, t, C_WHITE);
        } else
            cv_text(11, y + 65, &FONT_XS, "ALL UNLOCKED", C_HI);
    }
#endif

    /* The USB tap is before or after the physical MASTER knob. */
    cv_rect(6, y + 77, 228, 13, C_BLOCK);
    cv_rect(6, y + 77, 2, 13, C_HI);
    cv_text(13, y + 79, &FONT_XS, "USB AUDIO  SEL+K3", C_GRAY);
    {
        const char *mode = set.usb_audio_fixed == 1u ? "FIXED" : "FOLLOW MASTER";
        cv_text(229 - text_w(&FONT_XS, mode), y + 79, &FONT_XS, mode, C_WHITE);
    }

    cv_rect(6, y + 93, 228, 10, armed ? C_HI : C_BLOCK);
    cv_text(14, y + 93, &FONT_XS, armed ? "TURN K4 AGAIN" : "RESET ALL", armed ? C_BLACK : C_WHITE);
    cv_text(229 - text_w(&FONT_XS, "SETTINGS + PATTERNS"), y + 93, &FONT_XS, "SETTINGS + PATTERNS",
            armed ? C_BLACK : C_DIM);
}
static void glo_view(const brk_status_t *st)
{
    uint32_t s, open = g_sec(ui.gpage);
    int32_t y = 0;
    for (s = 0; s + 1u < GSECS; s++) {  /* PACK takes the whole content area: its own accordion */
        glo_head(s, y, s == open);
        y += GS_H;
        if (s != open)
            continue;
        switch (ui.gpage) {
        case GP_MIDI: glo_midi(st, y); break;
        case GP_CHAN: glo_chan(y); break;
        case GP_LINK: glo_link(y); break;
        case GP_PITCH: glo_pitch(y); break;
        case GP_VOICES: glo_voices(y); break;
        default: glo_system(y); break;
        }
        y += GS_BODY;
    }
}
#endif
static void draw_global(const brk_status_t *st)   /* the content area (44..191) in three strips of 60, 60, 28 */
{
    uint32_t band;
    if (ui.gpage == GP_PACK) {
        arp_pack_draw();
        return;
    }
    for (band = 0; band < 3u; band++) {
        uint32_t top = band * 60u;
        cv_strip(band < 2u ? 60u : 28u);
        cv_oy = -(int32_t)top;
        glo_view(st);
        cv_oy = 0;
        cv_blit(0, 44u + top);
    }
}

/* HOME's second part (1.9; the third before), the SPLIT (PRD S-030, S-035..S-040): K1 the MODE (OFF, BAR as 1.5,
 * BEAT, ROLES, PHRASE, ROULETTE), K2 break B, K3 A's bar, K4 B's bar; SEL + K1 the mode's option, SEL + K2 B's
 * TEMPO, SEL + K3 its PITCH, SEL + K4 its LEVEL. The panel shows both breaks, B's settings and how the mode plays */
static const char *const SPM_NAME[SPM_N] = {"BAR", "BEAT", "ROLES", "PHRASE", "ROULETTE"};
static const char *const SPT_NAME[SPT_N] = {"FIT", "KEEP PITCH", "MIDDLE", "B LEADS"};
static const char *split_opt_name(uint32_t m, uint32_t o)
{
    static const char *const BEAT[3] = {"1/4", "1/2", "1/8"};
    static const char *const ROLE[4] = {"SNARES", "KICKS", "HATS", "KICKS + SNARES"};
    static const char *const PHR[4] = {"A A A B", "A A B B", "A B A A", "7 + 1"};
    static const char *const EVERY[3] = {"8 BARS", "4 BARS", "16 BARS"};
    return m == SPM_BEAT ? BEAT[o % 3u] : m == SPM_ROLES ? ROLE[o % 4u] : m == SPM_PHRASE ? PHR[o % 4u]
         : m == SPM_ROULETTE ? EVERY[o % 3u] : "";
}
static uint8_t sp_part;                  /* SPLIT's part on HOME's accordion: 0 MAIN, 1 B (B's own: as SEL + the knobs),
                                          * 2 BASS (CH_SPLIT_BASS) */
#if CH_SPLIT_BASS
#define SP_PARTS 3u
#else
#define SP_PARTS 2u
#endif
static int sp_b(void) { return (ui.btn & 1u << B_SEL) || sp_part == 1u; }
#if CH_SPLIT_BASS
/* SPLIT's BASS (docs/PRD_BASS.md 10): K1 FOLLOW, K2 PLAYS, K3 NOTE, K4 UNDER; the bass's sound is EDIT's */
static int sp_bass(void) { return sp_part == 2u && !(ui.btn & 1u << B_SEL); }
static const char *const SB_KNOB[4] = {"FOLLOW", "PLAYS", "NOTE", "UNDER"};
static const char *const SB_FOLLOW[SBF_N] = {"OFF", "BREAK B", "BREAK A"};
static const char *const SB_PLAYS[SBP_N] = {"KICKS", "HITS", "HOLD", "LINE"};
static const char *const SB_UNDER[SBU_N] = {"FULL", "DUCK", "OUT"};
static uint32_t sb_root(void) { return 24u + 12u * (set.bass_oct > 3u ? 3u : set.bass_oct) + set.sbass_note % 12u; }
static void sbass_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, SB_FOLLOW[set.sbass_follow % SBF_N]);
    else if (i == 1)
        text_cat(t, SB_PLAYS[set.sbass_plays % SBP_N]);
    else if (i == 2)
        note_text((int32_t)sb_root(), t);
    else
        text_cat(t, SB_UNDER[set.sbass_under % SBU_N]);
}
static void sbass_turn(int i, int32_t d)
{
    char t[16];
    int32_t s = d > 0 ? 1 : -1;
    if (i == 0)
        set.sbass_follow = (uint8_t)clamp((int32_t)(set.sbass_follow % SBF_N) + s, 0, SBF_N - 1);
    else if (i == 1)
        set.sbass_plays = (uint8_t)clamp((int32_t)(set.sbass_plays % SBP_N) + s, 0, SBP_N - 1);
    else if (i == 2)
        set.sbass_note = (uint8_t)(((int32_t)(set.sbass_note % 12u) + d % 12 + 12) % 12);
    else
        set.sbass_under = (uint8_t)clamp((int32_t)(set.sbass_under % SBU_N) + s, 0, SBU_N - 1);
    sbass_value(i, t);
    app_say(SB_KNOB[i], t);
    redraw_bf();
    changed();
}
#endif
static void split_value(int i, char *t)
{
    t[0] = 0;
#if CH_SPLIT_BASS
    if (sp_part == 2u) {
        sbass_value(i, t);
        return;
    }
#endif
    if (i == 0)
        text_cat(t, set.split ? SPM_NAME[split_mode_now()] : "OFF");
    else if (i == 1)
        text_cat(t, break_name(split_b_of(set.brk)));
    else
        text_cat(t, set.split_bars >> (i - 2) & 1u ? "BAR 2" : "BAR 1");
}
/* SEL + K1..K4's values: the mode's option, B's tempo, pitch and level */
static void split_sel_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, set.split && split_mode_now() != SPM_BAR ? split_opt_name(split_mode_now(), split_opt_now())
                    : "NONE");
    else if (i == 1)
        text_cat(t, SPT_NAME[set.split_tempo < SPT_N ? set.split_tempo : 0u]);
    else {
        int32_t v = i == 2 ? set.split_pitch : set.split_gain;
        if (i == 3 && v == SPG_AUTO) {
            text_cat(t, "AUTO");
            return;
        }
        if (v > 0)
            text_cat(t, "+");
        int_text(v, t + (v > 0));
        text_cat(t, i == 2 ? " ST" : " DB");
    }
}

static void split_turn(int i, int32_t d)
{
    char t[24];
    static const char *const SN[4] = {"SPLIT", "BREAK B", "BAR OF A", "BAR OF B"};
    static const char *const SS[4] = {"OPTION", "B TEMPO", "B PITCH", "B LEVEL"};
    uint32_t was = set.split | (uint32_t)set.split_b << 8 | (uint32_t)set.split_bars << 16 |
                   (uint32_t)set.split_mode << 24, was2 = set.split_opt | (uint32_t)set.split_tempo << 8 |
                   (uint32_t)(uint8_t)set.split_pitch << 16 | (uint32_t)(uint8_t)set.split_gain << 24;
    int32_t s = d > 0 ? 1 : -1;
    int sel = sp_b();
#if CH_SPLIT_BASS
    if (sp_bass()) {
        sbass_turn(i, d);
        return;
    }
#endif
    if (sel) {                           /* B (or SEL + a knob): B's own settings, the mode's option */
        if (i == 0) {
            uint32_t n = SPM_OPTS[split_mode_now()];
            set.split_opt = (uint8_t)clamp((int32_t)split_opt_now() + s, 0, (int32_t)n - 1);
        } else if (i == 1)
            set.split_tempo = (uint8_t)clamp((int32_t)(set.split_tempo < SPT_N ? set.split_tempo : 0u) + s, 0,
                                             SPT_N - 1);
        else if (i == 2)
            set.split_pitch = (int8_t)clamp((int32_t)set.split_pitch + d, -12, 12);
        else                             /* AUTO below -12 dB */
            set.split_gain = (int8_t)(set.split_gain == SPG_AUTO ? (s > 0 ? -12 : SPG_AUTO)
                                      : set.split_gain <= -12 && s < 0 ? SPG_AUTO
                                      : clamp((int32_t)set.split_gain + d, -12, 6));
    } else if (i == 0) {                 /* OFF, then the modes */
        int32_t v = clamp((set.split ? 1 + (int32_t)split_mode_now() : 0) + s, 0, SPM_N);
        set.split = v > 0;
        if (v > 0 && (uint32_t)(v - 1) != set.split_mode) {
            set.split_mode = (uint8_t)(v - 1);
            set.split_opt = 0u;
        }
    } else if (i == 1)
        set.split_b = split_b_step(d);
    else if (d > 0)
        set.split_bars |= (uint8_t)(1u << (i - 2));
    else
        set.split_bars &= (uint8_t)~(1u << (i - 2));
    if (was != (set.split | (uint32_t)set.split_b << 8 | (uint32_t)set.split_bars << 16 |
                (uint32_t)set.split_mode << 24) ||
        was2 != (set.split_opt | (uint32_t)set.split_tempo << 8 | (uint32_t)(uint8_t)set.split_pitch << 16 |
                 (uint32_t)(uint8_t)set.split_gain << 24)) {
        if (!set.split)
            brk_half_ctx(ch_engine, -1);
        split_phrase_apply();            /* (PHRASE's bars at once) */
        if ((set.split || i == 0) && !(sel && i == 0 && split_mode_now() >= SPM_PHRASE))
            break_ask(set.brk);          /* the break again, at the next bar (break_poll); PHRASE's and ROULETTE's
                                          * options need none */
    }
    if (sel) {                           /* (said after the break's own words: the knob's are the news) */
        split_sel_value(i, t);
        app_say(SS[i], t);
    } else {
        split_value(i, t);
        app_say(SN[i], t);
    }
    ui.redraw |= RG_BLOCKS;
    changed();
}

/* ROULETTE (S-039): while playing, a new break B every n bars (not A, not the one playing), asked in the n-th bar
 * so it comes in on the bar line after it */
static void split_roulette(void)
{
    static int8_t was = -1;
    static uint32_t bars;
    brk_status_t st;
    if (!set.split || split_mode_now() != SPM_ROULETTE || n_breaks < 3u) {
        bars = 0u;
        return;
    }
    brk_status_ctx(ch_engine, &st);
    if (!st.playing) {
        bars = 0u;
        was = -1;
        return;
    }
    if (st.bar16 == 0 && was != 0 && ++bars % SP_EVERY[split_opt_now()] == 0u && brk_next < 0) {
        uint32_t now = split_b_of(set.brk), b = now, k;
        for (k = 0; k < 8u && (b == now || b == set.brk); k++)
            b = fx_hash(plat_ms() + k * 7919u + bars) % n_breaks;
        if (b != now && b != set.brk) {
            set.split_b = (uint8_t)(b + 1u);
            break_ask(set.brk);
            app_say("ROULETTE", break_name(b));
        }
    }
    was = st.bar16;
}

/* SPLIT open on HOME's accordion, its rows from y: A and B, each its bar; MAIN: the mode (and whether it is in);
 * B: what B plays (its TEMPO, PITCH, LEVEL) */
static void split_pair_cards(int32_t y, int on)
{
    if (on) {
        cv_rect(8, y, 103, 22, C_HI);
        cv_text(8 + (103 - text_w(&FONT_B, "A")) / 2, y + 1, &FONT_B, "A", C_BLACK);
        cv_text(115, y + 5, &FONT_B, "+", C_WHITE);
        cv_rect(129, y, 103, 22, C_AMB);
        cv_text(129 + (103 - text_w(&FONT_B, "B")) / 2, y + 1, &FONT_B, "B", C_BLACK);
        return;
    }
    cv_rect(8, y, 103, 22, C_BLOCK);
    cv_rect(8, y, 3, 22, C_AMB);
    cv_text(16, y + 1, &FONT_XS, "BREAK A", C_HI);
    cv_text(16, y + 10, &FONT_T, break_name(set.brk), C_HI);
    cv_text(115, y + 5, &FONT_B, "+", C_WHITE);
    cv_rect(129, y, 103, 22, C_BLOCK);
    cv_rect(129, y, 3, 22, C_HI);
    cv_text(137, y + 1, &FONT_XS, "BREAK B", C_HI);
    cv_text(137, y + 10, &FONT_T, break_name(split_b_of(set.brk)), C_HI);
}
#if CH_SPLIT_BASS
/* SPLIT's BASS open: what it follows and how it plays, then the two bars as their slices (A's audio amber, B's orange,
 * the followed ones lit, dimmed for DUCK, hollow for OUT), the bass's notes under them in ice (where KICKS, HITS,
 * HOLD or LINE put them), the playhead and the slice sounding */
static void sbass_body(int32_t y)
{
    static const uint8_t LINE_H[4] = {0u, 0u, 12u, 7u};
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    brk_status_t st;
    char t[40], v[12];
    uint32_t k, n = b ? b->nslices : 0u, from, len, step = 0u, follow = set.sbass_follow % SBF_N, ready;
    int32_t x0 = 8, ww = 224, prev_in = 0;
    uint16_t ice = RGB(150, 220, 255);
    brk_status_ctx(ch_engine, &st);
    ready = set.split && b && b->split && n;
    from = ready ? sb_from(b) : 0u;
    len = ready ? b->len : 1u;
    t[0] = 0;                            /* the first row: BASS, what it does, its state */
    cv_text(8, y, &FONT_T, "BASS", C_GRAY);
    if (follow == SBF_OFF)
        text_cat(t, "OFF");
    else {
        text_cat(t, SB_PLAYS[set.sbass_plays % SBP_N]);
        text_cat(t, " UNDER ");
        text_cat(t, follow == SBF_B ? "B" : "A");
    }
    cv_text(48, y, &FONT_T, t, follow == SBF_OFF ? C_DIM : C_WHITE);
    {
        const char *state = !set.split ? "SPLIT OFF" : follow == SBF_OFF ? "K1 TO FOLLOW" : !st.playing ? "PLAY TO HEAR"
                          : sb_note >= 0 && sb_in ? "PLAYING" : "WAITING";
        cv_text(236 - text_w(&FONT_XS, state), y + 1, &FONT_XS, state,
                sb_note >= 0 && sb_in && st.playing ? ice : !set.split ? C_AMB : C_DIM);
    }
    y += 15;
    t[0] = 0;                            /* the sound: EDIT's engine, the root, UNDER */
    text_cat(t, BASS_ENGINE_NAME[set.bass_engine % BASS_ENGINE_COUNT]);
    text_cat(t, "  ");
    note_text((int32_t)sb_root(), v);
    text_cat(t, v);
    text_cat(t, "  BREAK ");
    text_cat(t, SB_UNDER[set.sbass_under % SBU_N]);
    cv_text(8, y, &FONT_XS, t, C_GRAY);
    y += 15;
    for (k = 0; k < n && ready; k++) {   /* the slices, the bass under them */
        int32_t xa = x0 + (int32_t)((float)b->slice[k] / (float)len * (float)ww),
                xb = x0 + (int32_t)((float)(k + 1u < n ? b->slice[k + 1u] : b->len) / (float)len * (float)ww) - 1;
        uint32_t isb = from >> k & 1u;
        int in = follow != SBF_OFF && (follow == SBF_B ? isb : !isb);
        uint16_t col = isb ? C_AMB : C_HI;
        int hit;
        if (xb <= xa)
            xb = xa + 1;
        if (!in)                         /* (not followed: its own colour, dimmed) */
            cv_rect(xa, y, xb - xa, 14, rgb_mix(col, C_BLACK, 175u));
        else if (set.sbass_under == SBU_OUT) {   /* OUT: hollow */
            cv_rect(xa, y, xb - xa, 14, C_BLOCK);
            cv_rect(xa, y, xb - xa, 2, col);
            cv_rect(xa, y + 12, xb - xa, 2, col);
        } else {                         /* FULL: lit; DUCK: lit, its middle dark */
            cv_rect(xa, y, xb - xa, 14, col);
            if (set.sbass_under == SBU_DUCK)
                cv_rect(xa, y + 4, xb - xa, 6, rgb_mix(col, C_BLACK, 140u));
        }
        if ((int32_t)k == st.slice && st.playing)
            cv_rect(xa, y + 15, xb - xa, 2, C_WHITE);
        hit = in && (set.sbass_plays == SBP_KICKS ? (roles_now[k] >> ROLE_KICK & 1u) != 0u
                     : set.sbass_plays == SBP_HOLD ? !prev_in : 1);
        if (in) {                        /* the bass lane: its notes (HOLD: one long one through) */
            int32_t h = set.sbass_plays == SBP_LINE ? (int32_t)LINE_H[step & 3u] : 0, ny = y + 34 - h / 2 - 3;
            if (hit && !prev_in)
                step = 0u;
            if (hit && set.sbass_plays == SBP_LINE)
                h = (int32_t)LINE_H[step++ & 3u], ny = y + 34 - h / 2 - 3;
            if (set.sbass_plays == SBP_HOLD || set.sbass_plays == SBP_KICKS)
                cv_rect(xa, y + 31, xb - xa + 1, 3, rgb_mix(ice, C_BLACK, 150u));   /* (held on) */
            if (hit && set.sbass_plays != SBP_HOLD)
                cv_rect(xa, ny, xb - xa > 2 ? xb - xa - 1 : 2, 6, ice);
            else if (hit)
                cv_rect(xa, y + 29, 3, 7, ice);
        }
        prev_in = in;
    }
    if (!ready) {
        cv_rect(8, y, 224, 14, C_BLOCK);
        cv_text(16, y + 1, &FONT_T, set.split ? "WAITING FOR THE SPLIT" : "SPLIT OFF: TURN K1 ON MAIN", C_GRAY);
    } else if (st.playing && st.pos >= 0.0f) {   /* the playhead over both */
        int32_t px = x0 + (int32_t)(st.pos / (float)len * (float)ww);
        cv_rect(px, y - 2, 1, 42, C_WHITE);
    }
    cv_rect(8, y + 41, 224, 14, C_BLOCK);
    cv_rect(8, y + 41, 3, 14, ice);
    cv_text(16, y + 42, &FONT_XS, "K1 FOLLOW / K2 PLAYS / K3 NOTE / K4 UNDER", C_WHITE);
}
#endif
static void split_body(int32_t y)
{
    char t[40], v[16];
#if CH_SPLIT_BASS
    if (sp_part == 2u) {
        sbass_body(y);
        return;
    }
#endif
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    brk_status_t st;
    uint32_t k, m = split_mode_now();
    int on = set.split != 0u;
    brk_status_ctx(ch_engine, &st);
    if (!set.split) {
        cv_rect(8, y, 224, 15, C_BLOCK);
        cv_rect(8, y, 3, 15, C_AMB);
        cv_text(16, y + 1, &FONT_T, "SPLIT OFF", C_WHITE);
        {
            const char *nav = sp_part ? "SELECT: MAIN" : "K1 / MODE";
            cv_text(232 - text_w(&FONT_XS, nav), y + 3, &FONT_XS, nav, C_AMB);
        }
        split_pair_cards(y + 18, 0);
        cv_text(8, y + 44, &FONT_T, "TWO BREAKS / ONE PATTERN", C_WHITE);
        cv_rect(8, y + 59, 224, 14, C_HI);
        cv_text(16, y + 60, &FONT_T, sp_part ? "SELECT TO MAIN / K1 TO BAR" : "TURN K1 TO BAR", C_BLACK);
        cv_text(8, y + 78, &FONT_XS, "SEL + ENV: PAGE GUIDE", C_AMB);
        return;
    }
    for (k = 0; k < 2u; k++) {
        int32_t yy = y + (int32_t)k * 13;
        const char *state = !b || !b->split ? "WAIT" :
                            st.half == (int32_t)k ? "SOLO" : st.half >= 0 ? "MUTED" : "LIVE";
        uint16_t color = !b || !b->split || (st.half >= 0 && st.half != (int32_t)k) ? C_DIM :
                         st.half == (int32_t)k ? C_HI : C_GRAY;
        cv_text(8, yy, &FONT_T, k ? "B" : "A", C_GRAY);
        cv_text(24, yy, &FONT_T, break_name(k ? split_b_of(set.brk) : set.brk), C_HI);
        cv_text(132, yy + 1, &FONT_XS, state, color);
        cv_text(186, yy + 1, &FONT_XS, set.split_bars >> k & 1u ? "ITS BAR 2" : "ITS BAR 1", C_DIM);
    }
    y += 26;
    t[0] = 0;
    if (sp_part) {                       /* B's TEMPO, PITCH, LEVEL */
        for (k = 1; k < 4u; k++) {
            split_sel_value((int)k, v);
            if (k > 1u)
                text_cat(t, "  ");
            text_cat(t, v);
        }
        cv_text(8, y, &FONT_T, "B PLAYS", C_GRAY);
    } else {
        text_cat(t, SPM_NAME[m]);
        if (m != SPM_BAR) {
            text_cat(t, " ");
            text_cat(t, split_opt_name(m, split_opt_now()));
        }
        cv_text(8, y, &FONT_T, "MODE", C_GRAY);
        if (on) {
            const char *state = brk_next >= 0 ? "NEXT BAR" : b && b->split ? "LIVE" : "WAITING";
            cv_text(236 - text_w(&FONT_XS, state), y + 1, &FONT_XS, state,
                    brk_next >= 0 ? C_AMB : b && b->split ? C_HI : C_DIM);
        }
    }
    cv_text(64, y, &FONT_T, t, C_WHITE);
    split_pair_cards(y + 20, 1);
    {
        static const char *const H[SPM_N] = {"BAR 1 A / BAR 2 B", "A AND B TRADE BEATS", "SWAP ROLES: GROOVE + HITS",
                                             "PLAY A AND B IN A PHRASE", "B CHANGES FROM THE BANK"};
        cv_rect(8, y + 45, 224, 14, C_BLOCK);
        cv_rect(8, y + 45, 3, 14, C_HI);
        cv_text(16, y + 46, &FONT_XS, sp_part ? "K1 OPT / K2 TEMPO / K3 PITCH / K4 LEVEL" : H[m],
                C_WHITE);
        cv_text(8, y + 64, &FONT_XS, "SEL + ENV: PAGE GUIDE", C_AMB);
    }
}

/* HOME's fourth part, LOOP (1.7, PRD_PACKS PS-003): a pack break's own loop, as its pack set it and as you change it
 * here (saved with SAVE, per pack): K1 LENGTH, the window (2 bars .. 1/4 bar), K2 its first step, K3 pitch, K4 gain. SEL + a
 * knob: back to the pack's. The break follows at the next bar. Built-in breaks: as they are */
static const char *const LOOP_LEN[4] = {"2 BARS", "1 BAR", "1/2 BAR", "1/4 BAR"};
static uint32_t loop_len_i(uint32_t steps) { return steps >= 32u ? 0u : steps >= 16u ? 1u : steps >= 8u ? 2u : 3u; }
static void loop_value(int i, char *t)
{
    const bank_sset_t *ss = sset_of(set.brk);
    t[0] = 0;
    if (!ss) {
        text_cat(t, i ? "" : "BUILT IN");
        return;
    }
    if (i == 0)
        text_cat(t, LOOP_LEN[loop_len_i(ss->loop_steps)]);
    else if (i == 1) {
        text_cat(t, "STEP ");
        int_text((int32_t)ss->loop_start + 1, t + 5);
    } else {
        int32_t v = i == 2 ? ss->pitch : ss->gain_db;
        if (v > 0)
            text_cat(t, "+");
        int_text(v, t + (v > 0));
        if (i == 3)
            text_cat(t, " DB");
    }
}
static void loop_turn(int i, int32_t d)
{
    char t[16];
    static const char *const LN[4] = {"LENGTH", "FROM", "PITCH", "GAIN"};
    bank_sset_t *ss = set.brk < n_user && set.brk < BANK_SLOTS ? &mq.ss[set.brk] : 0;
    if (!ss) {
        app_say("LOOP", "PACK BREAKS ONLY");
        return;
    }
    if (ui.btn & 1u << B_SEL) {          /* SEL + a knob: the pack's own again */
        ss_from_pack(set.brk);
        app_say("LOOP", "AS THE PACK HAS IT");
    } else {
        if (i == 0)
            ss->loop_steps = (uint8_t)(32u >> clamp((int32_t)loop_len_i(ss->loop_steps) + (d > 0 ? 1 : -1), 0, 3));
        else if (i == 1)
            ss->loop_start = (uint8_t)clamp((int32_t)ss->loop_start + d, 0, 32 - (int32_t)ss->loop_steps);
        else if (i == 2)
            ss->pitch = (int8_t)clamp((int32_t)ss->pitch + d, -24, 24);
        else
            ss->gain_db = (int8_t)clamp((int32_t)ss->gain_db + d, -24, 12);
        if (ss->loop_start + ss->loop_steps > 32u)
            ss->loop_start = (uint8_t)(32u - ss->loop_steps);
        loop_value(i, t);
        app_say(LN[i], t);
    }
    break_ask(set.brk);                  /* the break again, at the next bar */
    redraw_bf();
}
/* LOOP open on HOME's accordion, its rows from y: the break, its two bars' 16ths with the window lit */
static void loop_body(int32_t y)
{
    const bank_sset_t *ss = sset_of(set.brk);
    uint32_t k;
    cv_text(8, y, &FONT_T, break_name(set.brk), C_HI);
    for (k = 0; k < 32u; k++) {
        int in = ss && k >= ss->loop_start && k < (uint32_t)ss->loop_start + ss->loop_steps;
        cv_rect(8 + (int32_t)k * 7, y + 16, 6, 14, !ss || in ? C_BLOCK_HI : C_BLOCK);
        if (!(k & 3u))
            cv_rect(8 + (int32_t)k * 7, y + 32, 1, 4, k & 15u ? C_LINE : C_GRAY);
    }
    cv_text(8, y + 40, &FONT_XS, ss ? "SEL + A KNOB: AS THE PACK HAS IT" : "A PACK BREAK'S OWN LOOP: LOAD A PACK", C_DIM);
}

static void global_part(uint32_t g)      /* GLOBAL open on part g */
{
    ui.gpage = (uint8_t)g;
    ui.page = PG_GLOBAL;
    ui.reset_t = 0u;                     /* (RESET ALL asks again) */
    redraw_bf();
    page_say();
}
static void global_walk(int32_t d)       /* SELECT on GLOBAL: d parts along the accordion, stopping at its ends */
{
    if (ui.gpage == GP_PACK) {
        arp_pack_select(d);
        return;
    }
    int32_t p = (int32_t)g_pos(ui.gpage) + d;
    int32_t last = (int32_t)G_SEC_AT[GSECS - 1u] - 1; /* PACK opens with GLO; SYSTEM remains SELECT's last part */
    global_part(G_ORDER[clamp(p, 0, last)]);
}
static void global_button(void)          /* GLO: GLOBAL (CONNECT's MIDI); again, the next section */
{
    global_part(ui.page == PG_GLOBAL ? G_ORDER[G_SEC_AT[(g_sec(ui.gpage) + 1u) % GSECS]] : GP_MIDI);
}
