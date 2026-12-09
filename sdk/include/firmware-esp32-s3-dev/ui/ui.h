/*
 * ui.h — tabbed page framework on gfx, with fixed chrome:
 *
 *   y 0..19    title bar, fixed columns (x px, 8x16 font, 8 px gaps):
 *                4 ROBOTOS   64 v<fw> (<=15 ch); uptime lives on HOME
 *              196 LNK  228 AUD  260 WIF  288 4 signal bars  311 led dot
 *              WIF: dim=no creds, blink amber=connecting, green=IP,
 *              cyan=IP+zenoh; bars = rssi (dBm stays on the NET page)
 *   y 20..45   tab strip
 *   y 46..221  body (pages draw/hit-test in BODY coords: y' = y-46)
 *   y 222..239 footer: page hint (cut with ".." before the counter)
 *              + "N/M" right-aligned to x 312
 *
 * Touch events carry an event type: pads react on RUI_EV_DOWN,
 * sliders on DOWN|MOVE. Pages are clipped mentally to the body —
 * draw code must add RUI_BODY_Y to content y.
 */
#ifndef RB_UI_H
#define RB_UI_H

#include <stdint.h>

#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RUI_BRAND_TAP_W 184 /* brand + version zone — tap cycles groups */

/* title-bar columns (see the layout above) */
#define RUI_TB_BRAND_X   4
#define RUI_TB_VER_X     64
#define RUI_TB_VER_MAX   15  /* "v0.4.1-rc1" — fits before LNK at x 196 */
#define RUI_TB_UPTIME_X  124 /* legacy coordinate; title no longer draws uptime */
#define RUI_TB_LNK_X     196
#define RUI_TB_AUD_X     228
#define RUI_TB_WIF_X     260
#define RUI_TB_BARS_X    288 /* 4 bars, 3 px wide, 1 px apart       */
#define RUI_TB_LED_CX    311
#define RUI_TB_TEXT_Y    2
#define RUI_TITLE_H 20
#define RUI_TAB_Y   20
#define RUI_TAB_H   26
#define RUI_BODY_Y  46
#define RUI_BODY_H  176
#define RUI_FOOT_Y  222
#define RUI_FOOT_H  18
#define RUI_MAX_GROUPS      4  /* one group's tabs shown at a time   */
#define RUI_GROUP_MAX_PAGES 7  /* 320px / 7 fits four-character tab labels */
#define RUI_NAME_MAX        8  /* tab label incl NUL (4 visible ch)  */
#define RUI_HINT_MAX       40  /* footer text incl NUL               */

/* Page flags — ownership + behavior, set at add time */
#define RUI_PG_REMOTE  0x01    /* DrawCmd canvas — host-owned body   */
#define RUI_PG_DYNAMIC 0x02    /* removable via rui_page_remove       */
#define RUI_TAB_ACTIVE  RBGFX_RGB(40, 90, 160)

/* touch event types delivered to page->touch */
typedef enum {
    RUI_EV_DOWN = 0,   /* press edge — pads/buttons react here    */
    RUI_EV_MOVE,       /* held + moved — sliders use this        */
    RUI_EV_UP          /* release at last position (synthesized) */
} rui_ev_t;

typedef struct rui_page rui_page_t;
struct rui_page {
    const char *name;
    const char *hint;                          /* footer text      */
    void (*draw)(rbgfx_t *g, rui_page_t *p);      /* body-coord paint */
    void (*tick)(rbgfx_t *g, rui_page_t *p);      /* periodic; may 0  */
    int  (*touch)(rui_page_t *p, int x, int y, rui_ev_t ev);
    void *ctx;
    uint8_t flags;                             /* RUI_PG_*          */
};

/* A group of tabs — exactly one group's tabs are shown at a time
 * (title bar shows the group tag). Caller owns the struct like
 * pages — no heap anywhere. */
typedef struct rui_group rui_group_t;
struct rui_group {
    const char *name;                       /* <=4 chars, title tag */
    rui_page_t *pages[RUI_GROUP_MAX_PAGES];   /* borrowed pointers    */
    int n, cur;                             /* cur = last-visited   */
};

/* live status for the title bar — the app fills this once */
typedef struct {
    uint32_t (*uptime_s)(void *ud);   /* seconds since boot       */
    int      (*link_alive)(void *ud); /* heartbeat flowing        */
    int      (*audio_ready)(void *ud);
    /* 0 = no creds, 1 = connecting/retrying, 2 = wifi up,
     * 3 = wifi + zenoh session */
    int      (*wifi_state)(void *ud);
    int      (*wifi_rssi)(void *ud);  /* live dBm; <0 while up      */
    const uint8_t *led;               /* current led {r,g,b}      */
    const char *fw_version;           /* "0.3.3" — shown as v0.3.3  */
    void *ud;
} rui_status_t;

typedef struct ui rui_t;
struct ui {
    rbgfx_t *g;
    rui_group_t *groups[RUI_MAX_GROUPS];
    int n_groups, cur_group;
    rui_status_t st;
    int active;          /* gesture currently in the body         */
    int last_x, last_y;  /* last touch pos — UP rides it, not 0,0 */
    int chrome_latched;  /* press started on chrome — eat till up */
    char last_hint[RUI_HINT_MAX]; /* last footer text, owned fixed storage */
    uint32_t last_s;     /* seconds cache for title status blink         */
    /* front-page change hook — app uses it to emit UiEvent         */
    void (*on_focus)(rui_t *u, void *ud);
    void *focus_ud;
};

void rui_init(rui_t *u, rbgfx_t *g, const rui_status_t *st);

/* group ops — caller owns rui_group_t/rui_page_t storage */
int  rui_group_add(rui_t *u, rui_group_t *g);          /* -> group idx */
int  rui_page_add(rui_t *u, int grp, rui_page_t *p);   /* -> tab idx   */
/* unlink a page from its group; if it was front, selects a safe
 * fallback first. Dynamic/remote pages only — -1 if not found. */
int  rui_page_remove(rui_t *u, rui_page_t *p);

void rui_select(rui_t *u, int grp, int tab);
void rui_next_page(rui_t *u);   /* tab cycle in-group, wraps          */
void rui_prev_page(rui_t *u);
void rui_next_group(rui_t *u);  /* local group hop, skips host-only/empty, clamps */
void rui_prev_group(rui_t *u);
int  rui_current_group(const rui_t *u);
int  rui_current_page(const rui_t *u);   /* tab idx in current group */
rui_page_t *rui_front_page(rui_t *u);     /* the live page or NULL    */

/* ---- query (dynamic UI: counts and handles change at runtime) ---- */
int           rui_group_count(const rui_t *u);             /* n_groups */
int           rui_page_count(const rui_t *u, int grp);     /* tabs in grp */
rui_group_t   *rui_group_at(const rui_t *u, int grp);             /* -> group or
                                                          NULL */
rui_page_t    *rui_page_at(const rui_t *u, int grp, int tab);     /* -> page or
                                                          NULL */
int           rui_find_group(const rui_t *u,
                            const char *name);           /* -> idx, -1 */

void rui_touch(rui_t *u, int down, int x, int y);
void rui_tick(rui_t *u);         /* page tick + title-bar refresh    */

/* ---- widgets (body coords) -------------------------------------- */
int  rui_hit(int bx, int by, int bw, int bh, int tx, int ty);
void rui_btn(rbgfx_t *g, int x, int y, int w, int h, const char *label,
            uint16_t fg, int active);
/* slider: label x8 w32, value "%3u" right-aligned w40, track between */
void rui_slider(rbgfx_t *g, int x, int y, int w, const char *label,
               float v01, int pct);
float rui_slider_val(int x, int w, int tx); /* uses track x=x+44 */

#ifdef __cplusplus
}
#endif

#endif /* RB_UI_H */
