#include "hal.h"

#define GROUP_NAME            "KELOMPOK 01"

#define CELL_SIZE             4
#define GRID_W                (SCREEN_W / CELL_SIZE)   
#define GRID_H                (SCREEN_H / CELL_SIZE)   

#define POS_SHIFT             6
#define POS(x, y)             ((uint16_t)(((y) << POS_SHIFT) | (x)))
#define POS_X(p)              ((int)((p) & 63))
#define POS_Y(p)              ((int)((p) >> POS_SHIFT))
#define OCC_WORDS             64                       

#define FIELD_TOP             3
#define FIELD_BOTTOM          (GRID_H - 1)
#define FIELD_LEFT            0
#define PLAY_MIN_X            1
#define PLAY_MAX_X            (GRID_W - 2)
#define PLAY_MIN_Y            (FIELD_TOP + 1)
#define PLAY_MAX_Y            (GRID_H - 2)
#define PLAY_W                (PLAY_MAX_X - PLAY_MIN_X + 1)
#define PLAY_H                (PLAY_MAX_Y - PLAY_MIN_Y + 1)
#define PLAY_CELLS            (PLAY_W * PLAY_H)        

#define RING_SIZE             1024                     
#define RING_MASK             (RING_SIZE - 1)
#define MAX_LEN               PLAY_CELLS

#define START_LENGTH          4
#define LEVEL_SCORE_STEP      12
#define MAX_LEVEL             9
#define INITIAL_CHALLENGE_OBS 8
#define MAX_OBSTACLES         16

#define MAX_ENERGY            15    
#define BOOST_DRAIN_FRAMES    14u
#define COMBO_WINDOW          240u  
#define MAX_COMBO             4
#define ITEM_DURATION         320u  

#define BOSS_W                3
#define BOSS_H                3
#define BOSS_HOME_Y           (PLAY_MIN_Y + 1)
#define BOSS_HOVER_MAX_Y      (BOSS_HOME_Y + 2)
#define BOSS_DIVE_MAX_Y       (PLAY_MIN_Y + 9)
#define MAX_SHOTS             16

#define SHOT_TYPE_MASK        0x03u
#define SHOT_ZIGZAG           0x04u
#define SHOT_AGE_SHIFT        4u
#define SHOT_AGE_INC          0x10u

#define C_BG                  0x00
#define C_BG_ALT              0x04
#define C_PANEL               0x01
#define C_DIM                 0x49
#define C_BORDER              0x1F
#define C_BORDER_DARK         0x06
#define C_WHITE               0xFF
#define C_GOLD                0xFC
#define C_ORANGE              0xF0
#define C_SNAKE               0x18
#define C_SNAKE_ALT           0x1C
#define C_HEAD                0x9C
#define C_BOOST_HEAD          0xFF
#define C_BOOST_BODY          0x1F
#define C_FOOD                0xE0
#define C_LEAF                0x1C
#define C_CYAN                0x1F
#define C_MAGENTA             0xE3
#define C_MINE                0xE0
#define C_OBSTACLE            0x92
#define C_OBSTACLE_DARK       0x49
#define C_BOSS                0xE0
#define C_BOSS_DARK           0x80

typedef enum { ST_MENU, ST_BOSS_DIFF, ST_PLAY, ST_PAUSE, ST_GAMEOVER } state_t;
typedef enum { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT } direction_t;
typedef enum { MODE_BOSS, MODE_CHALLENGE, MODE_WRAP, MODE_COUNT } play_mode_t;
typedef enum { DIFF_NORMAL = 0, DIFF_HARD, DIFF_EXTREME, DIFF_COUNT } difficulty_t;
typedef enum { ITEM_NONE = 0, ITEM_FEVER, ITEM_TRIM, ITEM_MINE } item_t;
typedef enum {
    BOSS_PATROL = 0,
    BOSS_TELEGRAPH,
    BOSS_DIVE,
    BOSS_STUN,
    BOSS_RETREAT
} boss_ai_t;

typedef enum {
    ATK_TWIN_LASER = 0,   
    ATK_AIMED_SNIPE,      
    ATK_ZIGZAG_DRIFT,     
    ATK_TRIPLE_FAN,      
    ATK_SWOOP_DIVE,       
    ATK_CROSS_VOLLEY,     
    ATK_COUNT
} boss_atk_id_t;

typedef struct {
    uint8_t id;          
    uint8_t telegraph;   
    uint8_t cooldown;    
    uint8_t shot_count;  
    uint8_t min_phase;   
    uint8_t weight;      
    uint8_t tele_col;    
    uint8_t pad;         
} boss_atk_spec_t;

typedef struct {
    uint8_t x;
    uint8_t y;
    int8_t  vx;
    uint8_t info;
} projectile_t;

typedef struct {
    state_t      state;
    play_mode_t  mode;
    difficulty_t diff;
    direction_t  direction;

    
    uint16_t body[RING_SIZE];
    uint16_t head;
    uint16_t length;

    uint32_t occ[OCC_WORDS];   
    uint32_t blk[OCC_WORDS];   

    uint16_t food;
    uint16_t item_pos;
    item_t   item_type;
    uint32_t item_birth_frame;
    uint8_t  item_expired;
    uint16_t item_expired_pos;

    
    uint8_t      boss_active;
    boss_ai_t    boss_ai;
    uint8_t      boss_x;
    uint8_t      boss_y;
    uint8_t      boss_target_y;
    int8_t       boss_dir;
    uint8_t      boss_dir_timer;
    uint8_t      boss_hp;
    uint8_t      boss_max_hp;
    uint8_t      boss_enrage_hp;
    uint8_t      boss_shield;
    uint8_t      boss_atk_id;
    uint8_t      boss_cooldown;
    uint8_t      boss_hurt_timer;
    uint8_t      boss_invuln;
    uint8_t      boss_dirty;
    uint32_t     boss_move_frame;
    uint32_t     boss_ai_frame;
    uint32_t     boss_shield_frame;
    uint32_t     shot_step_frame;
    projectile_t shots[MAX_SHOTS];

    
    uint8_t  fx_x;
    uint8_t  fx_y;
    uint8_t  fx_col;
    uint8_t  fx_timer;
    uint16_t spark_pos;
    uint8_t  spark_timer;

    
    uint16_t obstacles[MAX_OBSTACLES];
    uint8_t  obstacle_count;
    uint8_t  obs_dirty;
    uint8_t  obs_dirty_idx;
    uint8_t  cur_level;

    int      score;
    int      best_score;
    uint8_t  combo;
    uint8_t  max_combo;
    uint32_t last_eat_frame;
    uint8_t  energy;
    uint8_t  boosting;
    uint8_t  prev_boosting;
    uint32_t last_drain_frame;

    uint32_t last_move_frame;
    uint8_t  base_interval;
    uint8_t  min_interval;
    uint8_t  move_interval;
    uint8_t  step_interval;
    uint8_t  turn_locked;
    uint8_t  moved;
    uint8_t  grew;
    uint8_t  tail_vacated;
    uint8_t  hud_dirty;
    uint8_t  food_dirty;
    uint8_t  item_dirty;
    uint8_t  won;
    uint8_t  menu_dirty;
    uint8_t  menu_picked;
    uint8_t  keyboard_monitor;

    uint16_t old_head_pos;
    uint16_t old_tail_pos;

    uint16_t erase_list[4];
    uint8_t  erase_n;

    int      seg_cache;
} game_t;

static game_t game;
static state_t last_drawn_state = (state_t)255;

static const boss_atk_spec_t BOSS_ATK_DATASHEET[ATK_COUNT] = {
    { ATK_TWIN_LASER,    16u,  46u,  2u,    0u,    4u,     C_ORANGE,  0u },
    { ATK_AIMED_SNIPE,   20u,  44u,  1u,    0u,    4u,     C_CYAN,    0u },
    { ATK_ZIGZAG_DRIFT,  22u,  50u,  2u,    0u,    3u,     C_MAGENTA, 0u },
    { ATK_TRIPLE_FAN,    24u,  52u,  3u,    0u,    3u,     C_GOLD,    0u },
    { ATK_SWOOP_DIVE,    26u,  60u,  0u,    0u,    2u,     C_WHITE,   0u },
    { ATK_CROSS_VOLLEY,  24u,  42u,  4u,    1u,    4u,     C_WHITE,   0u }
};

static const uint8_t ANIM_OFF[9][9] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 4, 4, 4, 4, 4, 4, 4, 4},
    {0, 2, 4, 4, 4, 4, 4, 4, 4},
    {0, 2, 3, 4, 4, 4, 4, 4, 4},
    {0, 1, 2, 3, 4, 4, 4, 4, 4},
    {0, 1, 2, 3, 4, 4, 4, 4, 4},
    {0, 1, 2, 2, 3, 4, 4, 4, 4},
    {0, 1, 2, 2, 3, 3, 4, 4, 4},
    {0, 1, 1, 2, 2, 3, 3, 4, 4},
};


static int  bit_test(const uint32_t *s, uint16_t p) { return (int)((s[p >> 5] >> (p & 31)) & 1u); }
static void bit_set(uint32_t *s, uint16_t p)        { s[p >> 5] |=  (1u << (p & 31)); }
static void bit_clr(uint32_t *s, uint16_t p)        { s[p >> 5] &= ~(1u << (p & 31)); }
static void bit_zero(uint32_t *s) { for (int i = 0; i < OCC_WORDS; i++) s[i] = 0; }


static void draw_center(int y, const char *s, uint8_t col, int scale)
{
    int x = (SCREEN_W - fb_text_width(s, scale)) >> 1;
    fb_text_big(x, y, s, col, scale);
}

static void draw_center_shadow(int y, const char *s, uint8_t col, int scale)
{
    int x = (SCREEN_W - fb_text_width(s, scale)) >> 1;
    fb_text_big(x + 1, y + 1, s, C_DIM, scale);
    fb_text_big(x, y, s, col, scale);
}

static uint16_t body_at_offset(const game_t *g, int offset)
{
    return g->body[(g->head - offset) & RING_MASK];
}

static int boss_contains_xy(const game_t *g, int x, int y)
{
    if (!g->boss_active) return 0;
    return (x >= (int)g->boss_x && x < (int)g->boss_x + BOSS_W &&
            y >= (int)g->boss_y && y < (int)g->boss_y + BOSS_H);
}

static int boss_contains(const game_t *g, uint16_t pos)
{
    return boss_contains_xy(g, POS_X(pos), POS_Y(pos));
}

static uint8_t cell_background(int x, int y)
{
    return ((x + y) & 1) ? C_BG : C_BG_ALT;
}

static void draw_cell(int x, int y, uint8_t color)
{
    fb_rect(x << 2, y << 2, CELL_SIZE, CELL_SIZE, color);
}

static void erase_cell(uint16_t pos)
{
    int x = POS_X(pos), y = POS_Y(pos);
    draw_cell(x, y, cell_background(x, y));
}

static int level_for_score(int score)
{
    int level = 1;
    while (score >= LEVEL_SCORE_STEP && level < MAX_LEVEL) {
        score -= LEVEL_SCORE_STEP;
        level++;
    }
    return level;
}

static uint8_t interval_for_score(const game_t *g, int score)
{
    int interval = (int)g->base_interval - ((level_for_score(score) - 1) >> 1);
    if (interval < (int)g->min_interval) interval = (int)g->min_interval;
    return (uint8_t)interval;
}

static uint8_t effective_interval(const game_t *g)
{
    uint8_t iv = g->move_interval;
    if (g->boosting) {
        iv >>= 1;
        if (iv < 2) iv = 2;
    }
    return iv;
}

static const char *mode_name(play_mode_t mode)
{
    if (mode == MODE_BOSS) return "BOSS MODE";
    if (mode == MODE_CHALLENGE) return "CHALLENGE";
    return "WRAP ARENA";
}

static const char *mode_description(play_mode_t mode)
{
    if (mode == MODE_BOSS) return "ENT SHOT / SPC RAM";
    if (mode == MODE_CHALLENGE) return "DYN BLOCKS + MINES";
    return "NO WALLS + HIGH SPD";
}

static const char *mode_tag(play_mode_t mode)
{
    if (mode == MODE_BOSS) return "B";
    if (mode == MODE_CHALLENGE) return "C";
    return "W";
}

static const char *diff_name(difficulty_t diff)
{
    if (diff == DIFF_NORMAL) return "NORMAL";
    if (diff == DIFF_HARD) return "HARD";
    return "EXTREME";
}

static const char *diff_desc(difficulty_t diff)
{
    if (diff == DIFF_NORMAL) return "HP 8 - BALANCED";
    if (diff == DIFF_HARD) return "HP 12 - FAST AI";
    return "HP 10 - IMPOSSIBLE";
}

static uint8_t seg_color(int ring_idx, uint8_t boosting)
{
    if (boosting) return C_BOOST_BODY;
    return (ring_idx & 1) ? C_SNAKE_ALT : C_SNAKE;
}

static uint16_t rand_play_cell(void)
{
    for (;;) {
        uint16_t r = rand16();
        int x = r & 63;
        int y = (r >> 6) & 31;
        if (x >= PLAY_MIN_X && x <= PLAY_MAX_X &&
            y >= PLAY_MIN_Y && y <= PLAY_MAX_Y)
            return POS(x, y);
    }
}

static int iabs(int v) { return v < 0 ? -v : v; }


static void draw_food(uint16_t pos)
{
    int cx = POS_X(pos), cy = POS_Y(pos);
    int px = cx << 2, py = cy << 2;

    fb_rect(px, py, 4, 4, cell_background(cx, cy));
    fb_rect(px + 1, py + 1, 2, 2, C_FOOD);
    fb_pixel(px + 2, py, C_LEAF);
    fb_pixel(px + 1, py + 1, C_GOLD);
}

static void draw_tactical_item(const game_t *g)
{
    if (g->item_type == ITEM_NONE) return;
    int cx = POS_X(g->item_pos), cy = POS_Y(g->item_pos);
    int px = cx << 2, py = cy << 2;
    uint8_t blink = (uint8_t)((frame_count() >> 3) & 1u);

    fb_rect(px, py, 4, 4, cell_background(cx, cy));
    if (g->item_type == ITEM_FEVER) {
        fb_frame(px, py, 4, 4, C_CYAN);
        fb_rect(px + 1, py + 1, 2, 2, blink ? C_WHITE : C_GOLD);
    } else if (g->item_type == ITEM_TRIM) {
        fb_rect(px + 1, py, 2, 4, C_MAGENTA);
        fb_rect(px, py + 1, 4, 2, C_MAGENTA);
        if (blink) fb_rect(px + 1, py + 1, 2, 2, C_WHITE);
    } else {
        fb_pixel(px, py, C_MINE);
        fb_pixel(px + 3, py, C_MINE);
        fb_pixel(px, py + 3, C_MINE);
        fb_pixel(px + 3, py + 3, C_MINE);
        fb_rect(px + 1, py + 1, 2, 2, blink ? C_GOLD : C_MINE);
    }
}

static void draw_boss(const game_t *g)
{
    if (!g->boss_active) return;
    int px = (int)g->boss_x << 2;
    int py = (int)g->boss_y << 2;
    int bw = BOSS_W << 2;   
    int bh = BOSS_H << 2;   
    uint8_t blink = (uint8_t)((frame_count() >> 2) & 1u);
    uint8_t hurt = (g->boss_hurt_timer > 0 && ((g->boss_hurt_timer >> 1) & 1u));

    uint8_t body_col = C_BOSS;
    uint8_t edge_col = C_BOSS_DARK;
    uint8_t core_col = C_GOLD;
    uint8_t wing_col = C_ORANGE;

    if (hurt) {
        body_col = C_WHITE;
        edge_col = C_GOLD;
        core_col = C_BOSS;
    } else if (g->boss_ai == BOSS_TELEGRAPH) {
        uint8_t tcol = BOSS_ATK_DATASHEET[g->boss_atk_id].tele_col;
        body_col = blink ? tcol : C_ORANGE;
        edge_col = C_WHITE;
        core_col = blink ? C_WHITE : tcol;
        wing_col = tcol;
    } else if (g->boss_ai == BOSS_STUN) {
        body_col = C_ORANGE;
        edge_col = C_GOLD;
        core_col = blink ? C_CYAN : C_WHITE;
    } else if (g->boss_hp <= g->boss_enrage_hp) {
        body_col = blink ? C_BOSS : C_MAGENTA;
    }

    fb_rect(px, py, bw, bh, body_col);
    fb_frame(px, py, bw, bh, g->boss_shield ? C_CYAN : edge_col);

    fb_rect(px + 1, py + bh - 3, 2, 3, wing_col);
    fb_rect(px + bw - 3, py + bh - 3, 2, 3, wing_col);
    fb_rect(px + 4, py + 4, 4, 4, core_col);
    fb_pixel(px + 3, py + 3, C_WHITE);
    fb_pixel(px + 8, py + 3, C_WHITE);
    fb_rect(px + 5, py + bh - 2, 2, 2, C_CYAN);

    if (g->boss_shield) {
        fb_frame(px + 1, py + 1, bw - 2, bh - 2, blink ? C_WHITE : C_CYAN);
    }
}

static void draw_shot_cell(int x, int y, uint8_t info)
{
    int px = x << 2, py = y << 2;
    uint8_t stype = info & SHOT_TYPE_MASK;

    fb_rect(px, py, 4, 4, cell_background(x, y));
    if (stype == 2u) {
        fb_rect(px + 1, py, 2, 4, C_CYAN);
        fb_rect(px + 1, py + 1, 2, 2, C_WHITE);
    } else if (info & SHOT_ZIGZAG) {
        fb_rect(px + 1, py, 2, 4, C_MAGENTA);
        fb_rect(px + 1, py + 1, 2, 2, C_WHITE);
    } else {
        fb_rect(px + 1, py, 2, 4, C_ORANGE);
        fb_rect(px + 1, py + 1, 2, 2, C_GOLD);
    }
}

static void draw_obstacle(uint16_t pos)
{
    int px = POS_X(pos) << 2, py = POS_Y(pos) << 2;

    fb_rect(px, py, CELL_SIZE, CELL_SIZE, C_OBSTACLE);
    fb_frame(px, py, CELL_SIZE, CELL_SIZE, C_OBSTACLE_DARK);
    fb_pixel(px + 1, py + 1, C_WHITE);
}

static void draw_head_box(int px, int py, uint8_t boosting, direction_t dir)
{
    uint8_t eye_col = boosting ? C_CYAN : C_BG;
    fb_rect(px, py, CELL_SIZE, CELL_SIZE, boosting ? C_BOOST_HEAD : C_HEAD);

    if (dir == DIR_UP) {
        fb_pixel(px + 1, py + 1, eye_col);
        fb_pixel(px + 2, py + 1, eye_col);
        fb_pixel(px + 1, py + 3, boosting ? C_GOLD : C_FOOD);
    } else if (dir == DIR_DOWN) {
        fb_pixel(px + 1, py + 2, eye_col);
        fb_pixel(px + 2, py + 2, eye_col);
        fb_pixel(px + 2, py,     boosting ? C_GOLD : C_FOOD);
    } else if (dir == DIR_LEFT) {
        fb_pixel(px + 1, py + 1, eye_col);
        fb_pixel(px + 1, py + 2, eye_col);
        fb_pixel(px + 3, py + 1, boosting ? C_GOLD : C_FOOD);
    } else {
        fb_pixel(px + 2, py + 1, eye_col);
        fb_pixel(px + 2, py + 2, eye_col);
        fb_pixel(px,     py + 2, boosting ? C_GOLD : C_FOOD);
    }
}

static void restore_cell_object(const game_t *g, uint16_t pos)
{
    int x = POS_X(pos), y = POS_Y(pos);

    if (pos == g->food) {
        draw_food(pos);
        return;
    }
    if (g->item_type != ITEM_NONE && pos == g->item_pos) {
        draw_tactical_item(g);
        return;
    }
    if (boss_contains(g, pos))
        return;

    if (g->length > 0 && pos == body_at_offset(g, 0)) {
        draw_head_box(x << 2, y << 2, g->boosting, g->direction);
        return;
    }
    if (bit_test(g->occ, pos)) {
        draw_cell(x, y, g->boosting ? C_BOOST_BODY : C_SNAKE);
        return;
    }
    if (bit_test(g->blk, pos)) {
        draw_obstacle(pos);
        return;
    }

    erase_cell(pos);
    for (int i = 0; i < MAX_SHOTS; i++) {
        if ((g->shots[i].info & SHOT_TYPE_MASK) != 0u &&
            (int)g->shots[i].x == x && (int)g->shots[i].y == y) {
            draw_shot_cell(x, y, g->shots[i].info);
            break;
        }
    }
}

static void clear_fx(game_t *g)
{
    int cx = (int)g->fx_x;
    int cy = (int)g->fx_y;
    for (int dy = -1; dy <= 1; dy++) {
        int y = cy + dy;
        if (y < PLAY_MIN_Y || y > PLAY_MAX_Y) continue;
        for (int dx = -1; dx <= 1; dx++) {
            int x = cx + dx;
            if (x < PLAY_MIN_X || x > PLAY_MAX_X) continue;
            restore_cell_object(g, POS(x, y));
        }
    }
    if (g->boss_active)
        g->boss_dirty = 1;
}

static void trigger_fx(game_t *g, int cx, int cy, uint8_t col)
{
    if (g->fx_timer > 0)
        clear_fx(g);
    g->fx_x = (uint8_t)cx;
    g->fx_y = (uint8_t)cy;
    g->fx_col = col;
    g->fx_timer = 6;
}

static void draw_fx(const game_t *g)
{
    int px = ((int)g->fx_x << 2) + 1;
    int py = ((int)g->fx_y << 2) + 1;
    int r = 6 - (int)g->fx_timer;
    uint8_t c = (g->fx_timer & 1u) ? C_WHITE : g->fx_col;

    if (px - r >= 4 && py - r >= 16)
        fb_pixel(px - r, py - r, c);
    if (px + r + 1 < SCREEN_W - 4 && py - r >= 16)
        fb_pixel(px + r + 1, py - r, c);
    if (px - r >= 4 && py + r + 1 < SCREEN_H - 4)
        fb_pixel(px - r, py + r + 1, c);
    if (px + r + 1 < SCREEN_W - 4 && py + r + 1 < SCREEN_H - 4)
        fb_pixel(px + r + 1, py + r + 1, c);
}


typedef struct {
    uint16_t head_old;
    uint16_t head_new;
    uint16_t tail_old;
    uint16_t hidx;
    uint16_t tidx;
    int8_t   hdx, hdy;
    int8_t   tdx, tdy;
    uint8_t  head_slide;
    uint8_t  tail_slide;
    uint8_t  off;
} anim_t;

static anim_t anim;

static int dir_mul(int d, int v) { return d > 0 ? v : (d < 0 ? -v : 0); }

static void advance_anim(const game_t *g, int to)
{
    if (to <= (int)anim.off) return;

    if (anim.tail_slide) {
        int tx = POS_X(anim.tail_old), ty = POS_Y(anim.tail_old);
        uint8_t bg = cell_background(tx, ty);
        int w = to - (int)anim.off;
        tx <<= 2;
        ty <<= 2;

        if (anim.tdx > 0)      fb_rect(tx + anim.off, ty, w, 4, bg);
        else if (anim.tdx < 0) fb_rect(tx + 4 - to, ty, w, 4, bg);
        else if (anim.tdy > 0) fb_rect(tx, ty + anim.off, 4, w, bg);
        else                   fb_rect(tx, ty + 4 - to, 4, w, bg);
    }

    if (anim.head_slide) {
        int ox = POS_X(anim.head_old) << 2;
        int oy = POS_Y(anim.head_old) << 2;
        uint8_t col = seg_color(anim.hidx, g->boosting);

        if (anim.hdx > 0)      fb_rect(ox, oy, to, 4, col);
        else if (anim.hdx < 0) fb_rect(ox + 4 - to, oy, to, 4, col);
        else if (anim.hdy > 0) fb_rect(ox, oy, 4, to, col);
        else                   fb_rect(ox, oy + 4 - to, 4, to, col);

        draw_head_box(ox + dir_mul(anim.hdx, to), oy + dir_mul(anim.hdy, to),
                      g->boosting, g->direction);
    }

    anim.off = (uint8_t)to;
}

static void draw_snake_all(const game_t *g)
{
    for (int i = (int)g->length - 1; i >= 1; i--) {
        uint16_t pos = body_at_offset(g, i);
        draw_cell(POS_X(pos), POS_Y(pos),
                  seg_color((g->head - i) & RING_MASK, g->boosting));
    }

    if (anim.tail_slide && anim.off < 4) {
        int tx = POS_X(anim.tail_old) << 2, ty = POS_Y(anim.tail_old) << 2;
        int rest = 4 - (int)anim.off;
        uint8_t col = seg_color(anim.tidx, g->boosting);

        if (anim.tdx > 0)      fb_rect(tx + anim.off, ty, rest, 4, col);
        else if (anim.tdx < 0) fb_rect(tx, ty, rest, 4, col);
        else if (anim.tdy > 0) fb_rect(tx, ty + anim.off, 4, rest, col);
        else                   fb_rect(tx, ty, 4, rest, col);
    }

    if (anim.head_slide) {
        int ox = POS_X(anim.head_old) << 2, oy = POS_Y(anim.head_old) << 2;
        draw_head_box(ox + dir_mul(anim.hdx, anim.off),
                      oy + dir_mul(anim.hdy, anim.off),
                      g->boosting, g->direction);
    } else {
        uint16_t h = body_at_offset(g, 0);
        draw_head_box(POS_X(h) << 2, POS_Y(h) << 2, g->boosting, g->direction);
    }
}

static void start_anim(game_t *g)
{
    uint16_t hnew = body_at_offset(g, 0);
    int ddx = POS_X(hnew) - POS_X(g->old_head_pos);
    int ddy = POS_Y(hnew) - POS_Y(g->old_head_pos);

    anim.head_old = g->old_head_pos;
    anim.head_new = hnew;
    anim.hidx = (uint16_t)((g->head - 1) & RING_MASK);
    anim.off = 0;
    anim.hdx = (int8_t)ddx;
    anim.hdy = (int8_t)ddy;
    anim.head_slide = (uint8_t)(iabs(ddx) + iabs(ddy) == 1);

    for (int i = 0; i < (int)g->erase_n; i++)
        if (g->erase_list[i] != hnew)
            erase_cell(g->erase_list[i]);

    anim.tail_slide = 0;
    if (g->tail_vacated) {
        uint16_t tnew = body_at_offset(g, (int)g->length - 1);
        int tdx = POS_X(tnew) - POS_X(g->old_tail_pos);
        int tdy = POS_Y(tnew) - POS_Y(g->old_tail_pos);

        anim.tail_old = g->old_tail_pos;
        anim.tidx = (uint16_t)((g->head - g->length) & RING_MASK);
        anim.tdx = (int8_t)tdx;
        anim.tdy = (int8_t)tdy;
        if (g->erase_n == 0 && iabs(tdx) + iabs(tdy) == 1)
            anim.tail_slide = 1;
        else if (g->old_tail_pos != hnew && g->erase_n == 0)
            erase_cell(g->old_tail_pos);

        if (g->boosting && g->spark_timer == 0 && g->old_tail_pos != hnew) {
            g->spark_pos = g->old_tail_pos;
            g->spark_timer = 5;
        }
    }
    g->erase_n = 0;

    if (!anim.head_slide && hnew != g->old_head_pos) {
        draw_cell(POS_X(g->old_head_pos), POS_Y(g->old_head_pos),
                  seg_color(anim.hidx, g->boosting));
        draw_head_box(POS_X(hnew) << 2, POS_Y(hnew) << 2,
                      g->boosting, g->direction);
    }
}


static void draw_arena_border(const game_t *g)
{
    int bx = FIELD_LEFT * CELL_SIZE;
    int by = FIELD_TOP * CELL_SIZE;
    int bw = GRID_W * CELL_SIZE;
    int bh = (FIELD_BOTTOM - FIELD_TOP + 1) * CELL_SIZE;
    uint8_t outer = g->boosting ? C_GOLD
                  : (g->mode == MODE_BOSS && g->diff == DIFF_EXTREME ? C_FOOD
                  : (g->mode == MODE_BOSS ? C_ORANGE : C_BORDER));

    if (g->mode == MODE_WRAP) {
        fb_frame(bx, by, bw, bh, C_DIM);
        fb_frame(bx + 1, by + 1, bw - 2, bh - 2, C_BG);
        for (int x = bx + 4; x < bx + bw - 4; x += 8) {
            fb_rect(x, by, 4, 1, outer);
            fb_rect(x, by + bh - 1, 4, 1, outer);
        }
        for (int y = by + 4; y < by + bh - 4; y += 8) {
            fb_rect(bx, y, 1, 4, outer);
            fb_rect(bx + bw - 1, y, 1, 4, outer);
        }
    } else {
        fb_frame(bx, by, bw, bh, outer);
        fb_frame(bx + 1, by + 1, bw - 2, bh - 2,
                 g->boosting ? C_ORANGE : C_BORDER_DARK);
    }
}

static void draw_hud(const game_t *g)
{
    fb_rect(0, 0, SCREEN_W, FIELD_TOP * CELL_SIZE, C_PANEL);
    fb_rect(0, FIELD_TOP * CELL_SIZE - 1, SCREEN_W, 1,
            g->boosting ? C_GOLD : C_BORDER);

    fb_text(3, 3, "S", C_CYAN);
    fb_number(9, 3, g->score, C_WHITE);
    fb_rect(31, 2, 1, 7, C_DIM);

    fb_text(35, 3, "B", C_GOLD);
    fb_number(41, 3, g->best_score, C_GOLD);
    fb_rect(63, 2, 1, 7, C_DIM);

    {
        char cb[3] = { 'X', (char)('0' + g->combo), 0 };
        uint8_t cc = (g->combo >= 3) ? C_GOLD : ((g->combo == 2) ? C_CYAN : C_DIM);
        fb_text(67, 3, cb, cc);
    }
    fb_rect(78, 2, 1, 7, C_DIM);

    fb_text(82, 3, "E", g->boosting ? C_GOLD : C_CYAN);
    fb_frame(88, 2, 34, 7, g->boosting ? C_GOLD : C_WHITE);
    fb_rect(90, 4, 30, 3, C_BG);
    if (g->energy > 0) {
        int bar_w = (int)g->energy << 1;
        fb_rect(90, 4, bar_w, 3, g->boosting ? C_GOLD : C_CYAN);
    }
    fb_rect(126, 2, 1, 7, C_DIM);

    if (g->mode == MODE_BOSS) {
        fb_text(130, 3, "H", g->boss_shield ? C_CYAN : C_FOOD);
        fb_frame(136, 2, 20, 7, g->boss_shield ? C_CYAN : C_WHITE);
        fb_rect(138, 4, 16, 3, C_BG);
        if (g->boss_hp > 0) {
            int hp_w = (int)g->boss_hp;
            if (g->diff == DIFF_NORMAL)
                hp_w = (int)g->boss_hp << 1;
            else if (g->diff == DIFF_HARD)
                hp_w = (int)g->boss_hp + ((int)g->boss_hp >> 2);
            else
                hp_w = (int)g->boss_hp + ((int)g->boss_hp >> 1) + 1;
            if (hp_w > 16) hp_w = 16;

            uint8_t hp_col = g->boss_shield ? C_CYAN
                           : (g->boss_hp <= g->boss_enrage_hp ? C_GOLD : C_FOOD);
            fb_rect(138, 4, hp_w, 3, hp_col);
        }
    } else {
        fb_text(130, 3, "L", C_SNAKE_ALT);
        fb_number(136, 3, (int)g->cur_level, C_WHITE);
        fb_rect(147, 2, 9, 7, C_BORDER_DARK);
        fb_text(150, 3, mode_tag(g->mode), C_WHITE);
    }
}

static void update_board_io(game_t *g)
{
    if (g->keyboard_monitor) {
        seg7_hex((uint16_t)(key_last_event() & 0x03FFu));
        g->seg_cache = -1;
    } else {
        int v = (g->state == ST_MENU || g->state == ST_BOSS_DIFF) ? g->best_score : g->score;
        if (v != g->seg_cache) {
            int hundreds = 0, rest = v;
            while (rest >= 100 && hundreds < 99) { rest -= 100; hundreds++; }
            score_show(hundreds, rest);
            g->seg_cache = v;
        }
    }

    if (g->state == ST_PLAY) {
        uint16_t mask = (g->energy == 0) ? 0u
                      : (uint16_t)(((1u << g->energy) - 1u) & 0x7FFFu);
        if (g->boosting && ((frame_count() >> 2) & 1u))
            mask &= 0x5555u;
        led_set(mask);
    } else {
        led_set(0);
    }
}

static void draw_playfield_background(const game_t *g)
{
    fb_clear(C_BG);
    for (int y = PLAY_MIN_Y; y <= PLAY_MAX_Y; y++)
        for (int x = PLAY_MIN_X; x <= PLAY_MAX_X; x++)
            draw_cell(x, y, cell_background(x, y));
    draw_arena_border(g);
}


static int cell_blocked_for_spawn(const game_t *g, uint16_t pos)
{
    int max_boss_y = (g->diff == DIFF_EXTREME) ? (BOSS_HOVER_MAX_Y + 2) : BOSS_HOVER_MAX_Y;
    if (bit_test(g->occ, pos) || bit_test(g->blk, pos)) return 1;
    if (g->tail_vacated && pos == g->old_tail_pos) return 1;
    if (g->boss_active) {
        if (boss_contains(g, pos) || POS_Y(pos) <= max_boss_y + BOSS_H)
            return 1;
    }
    return 0;
}

static void add_obstacle(game_t *g, uint16_t pos)
{
    g->obstacles[g->obstacle_count++] = pos;
    bit_set(g->blk, pos);
}

static int spawn_single_obstacle(game_t *g, int min_head_dist, int with_fx)
{
    uint16_t head_pos;
    int hx = GRID_W / 2;
    int hy = (PLAY_MIN_Y + PLAY_MAX_Y) / 2;

    if (g->obstacle_count >= MAX_OBSTACLES)
        return 0;

    if (g->length > 0) {
        head_pos = body_at_offset(g, 0);
        hx = POS_X(head_pos);
        hy = POS_Y(head_pos);
    }

    for (int tries = 0; tries < 64; tries++) {
        uint16_t cand = rand_play_cell();
        int x = POS_X(cand), y = POS_Y(cand);
        int too_close = 0;

        if (cell_blocked_for_spawn(g, cand)) continue;
        if (cand == g->food) continue;
        if (g->item_type != ITEM_NONE && cand == g->item_pos) continue;
        if (iabs(x - hx) + iabs(y - hy) <= min_head_dist) continue;

        for (int j = 0; j < (int)g->obstacle_count; j++) {
            int ox = iabs(x - POS_X(g->obstacles[j]));
            int oy = iabs(y - POS_Y(g->obstacles[j]));
            if (ox + oy <= 1) { too_close = 1; break; }
        }
        if (too_close) continue;

        add_obstacle(g, cand);
        if (with_fx) {
            g->obs_dirty_idx = (uint8_t)(g->obstacle_count - 1);
            g->obs_dirty = 1;
            trigger_fx(g, x, y, C_ORANGE);
        }
        return 1;
    }
    return 0;
}

static void setup_stage(game_t *g)
{
    const int center_x = GRID_W / 2;
    uint32_t now = frame_count();

    g->obstacle_count = 0;
    g->obs_dirty = 0;
    g->boss_active = 0;
    g->fx_timer = 0;
    g->spark_timer = 0;
    bit_zero(g->blk);
    for (int i = 0; i < MAX_SHOTS; i++)
        g->shots[i].info = 0;

    if (g->mode == MODE_BOSS) {
        g->boss_active = 1;
        g->boss_ai = BOSS_PATROL;
        g->boss_x = (uint8_t)(center_x - 1);
        g->boss_y = (uint8_t)BOSS_HOME_Y;
        g->boss_target_y = (uint8_t)BOSS_HOME_Y;
        g->boss_dir = 1;
        g->boss_dir_timer = (g->diff == DIFF_EXTREME) ? 10u : 24u;

        if (g->diff == DIFF_NORMAL) {
            g->boss_max_hp = 8u;
            g->boss_enrage_hp = 4u;
            g->boss_shield = 0u;
            g->boss_cooldown = 40u;
        } else if (g->diff == DIFF_HARD) {
            g->boss_max_hp = 12u;
            g->boss_enrage_hp = 6u;
            g->boss_shield = 0u;
            g->boss_cooldown = 28u;
        } else {
            g->boss_max_hp = 10u;
            g->boss_enrage_hp = 10u;
            g->boss_shield = 1u;
            g->boss_cooldown = 16u;
        }
        g->boss_hp = g->boss_max_hp;
        g->boss_atk_id = ATK_TWIN_LASER;
        g->boss_hurt_timer = 0;
        g->boss_invuln = 0;
        g->boss_dirty = 1;
        g->boss_move_frame = now;
        g->boss_ai_frame = now;
        g->boss_shield_frame = now;
        g->shot_step_frame = now;
        return;
    }

    if (g->mode == MODE_CHALLENGE) {
        for (int i = 0; i < INITIAL_CHALLENGE_OBS; i++)
            spawn_single_obstacle(g, 5, 0);
    }
}

static int place_food(game_t *g)
{
    for (int tries = 0; tries < 64; tries++) {
        uint16_t cand = rand_play_cell();
        if (cell_blocked_for_spawn(g, cand)) continue;
        if (g->item_type != ITEM_NONE && cand == g->item_pos) continue;
        g->food = cand;
        g->food_dirty = 1;
        return 1;
    }
    for (int y = PLAY_MIN_Y; y <= PLAY_MAX_Y; y++) {
        for (int x = PLAY_MIN_X; x <= PLAY_MAX_X; x++) {
            uint16_t cand = POS(x, y);
            if (cell_blocked_for_spawn(g, cand)) continue;
            if (g->item_type != ITEM_NONE && cand == g->item_pos) continue;
            g->food = cand;
            g->food_dirty = 1;
            return 1;
        }
    }
    g->won = 1;
    g->state = ST_GAMEOVER;
    return 0;
}

static void maybe_spawn_item(game_t *g)
{
    if (g->item_type != ITEM_NONE) return;
    if ((rand16() & 3u) != 0u) return;

    uint16_t head = body_at_offset(g, 0);
    for (int tries = 0; tries < 32; tries++) {
        uint16_t cand = rand_play_cell();
        if (cell_blocked_for_spawn(g, cand) || cand == g->food) continue;
        if (iabs(POS_X(head) - POS_X(cand)) + iabs(POS_Y(head) - POS_Y(cand)) <= 3)
            continue;

        g->item_pos = cand;
        g->item_birth_frame = frame_count();
        g->item_dirty = 1;

        uint16_t r = rand16() & 7u;
        if (g->length >= 10 && r <= 2u)
            g->item_type = ITEM_TRIM;
        else if ((g->mode == MODE_CHALLENGE || g->mode == MODE_BOSS ||
                  g->cur_level >= 2) && r >= 6u)
            g->item_type = ITEM_MINE;
        else
            g->item_type = ITEM_FEVER;
        return;
    }
}


static void move_boss_to(game_t *g, int new_x, int new_y)
{
    int old_x = (int)g->boss_x;
    int old_y = (int)g->boss_y;
    if (new_x == old_x && new_y == old_y) return;

    g->boss_x = (uint8_t)new_x;
    g->boss_y = (uint8_t)new_y;
    g->boss_dirty = 1;

    for (int dy = 0; dy < BOSS_H; dy++) {
        for (int dx = 0; dx < BOSS_W; dx++) {
            int cx = old_x + dx;
            int cy = old_y + dy;
            if (!boss_contains_xy(g, cx, cy))
                restore_cell_object(g, POS(cx, cy));
        }
    }
}

static void damage_boss(game_t *g, uint8_t dmg, int pts)
{
    if (!g->boss_active || g->boss_hp == 0) return;

    if (dmg >= g->boss_hp) g->boss_hp = 0;
    else g->boss_hp = (uint8_t)(g->boss_hp - dmg);

    g->boss_hurt_timer = 12;
    g->boss_invuln = (g->diff == DIFF_EXTREME) ? 22u : 16u;
    g->boss_dirty = 1;
    g->score += pts;
    g->hud_dirty = 1;
    trigger_fx(g, (int)g->boss_x + 1, (int)g->boss_y + 1, C_GOLD);

    if (g->boss_hp == 0) {
        int bonus = (g->diff == DIFF_EXTREME) ? 250
                  : ((g->diff == DIFF_HARD) ? 140 : 80);
        g->score += bonus;
        if (g->score > g->best_score)
            g->best_score = g->score;
        g->won = 1;
        g->state = ST_GAMEOVER;
    } else if (g->diff == DIFF_EXTREME && g->boss_ai == BOSS_PATROL) {
        int hx = POS_X(body_at_offset(g, 0));
        int dodge_dir = (hx <= (int)g->boss_x + 1) ? 1 : -1;
        int nx = (int)g->boss_x + dir_mul(dodge_dir, 3);
        if (nx < PLAY_MIN_X + 1) nx = PLAY_MIN_X + 1;
        if (nx > PLAY_MAX_X - BOSS_W) nx = PLAY_MAX_X - BOSS_W;
        move_boss_to(g, nx, (int)g->boss_y);
        if (g->boss_cooldown > 8u) g->boss_cooldown = 8u;
    }
}

static void break_boss_shield(game_t *g, int pts)
{
    g->boss_shield = 0;
    g->boss_shield_frame = frame_count();
    g->boss_hurt_timer = 8;
    g->boss_dirty = 1;
    g->score += pts;
    g->hud_dirty = 1;
    trigger_fx(g, (int)g->boss_x + 1, (int)g->boss_y + 1, C_CYAN);
}

static direction_t bounce_from_boss(const game_t *g, uint16_t head_pos)
{
    int hx = POS_X(head_pos);
    int hy = POS_Y(head_pos);

    if (hy >= (int)g->boss_y + BOSS_H) return DIR_DOWN;
    if (hy < (int)g->boss_y)           return DIR_UP;
    if (hx < (int)g->boss_x)           return DIR_LEFT;
    return DIR_RIGHT;
}

static void spawn_shot(game_t *g, int x, int y, int8_t vx, uint8_t info)
{
    if (x < PLAY_MIN_X || x > PLAY_MAX_X || y < PLAY_MIN_Y || y > PLAY_MAX_Y)
        return;

    for (int i = 0; i < MAX_SHOTS; i++) {
        if ((g->shots[i].info & SHOT_TYPE_MASK) == 0u) {
            g->shots[i].x = (uint8_t)x;
            g->shots[i].y = (uint8_t)y;
            g->shots[i].vx = vx;
            g->shots[i].info = info;
            draw_shot_cell(x, y, info);
            return;
        }
    }
}

static void fire_player_plasma(game_t *g)
{
    uint16_t head_pos;
    int hx, hy;
    uint8_t cost = (g->diff == DIFF_EXTREME) ? 4u : 3u;

    if (!g->boss_active || g->state != ST_PLAY) return;
    if (g->energy < cost) return;

    g->energy = (uint8_t)(g->energy - cost);
    g->hud_dirty = 1;

    head_pos = body_at_offset(g, 0);
    hx = POS_X(head_pos);
    hy = POS_Y(head_pos) - 1;

    if (boss_contains_xy(g, hx, hy)) {
        if (g->boss_shield) break_boss_shield(g, 6);
        else if (g->boss_invuln == 0) damage_boss(g, 1, 12);
        return;
    }

    spawn_shot(g, hx, hy, 0, 2u);
}

static uint8_t pick_boss_attack(const game_t *g)
{
    uint8_t phase = (g->boss_hp <= g->boss_enrage_hp) ? 1u : 0u;
    uint16_t total_w = 0;
    uint8_t valid[ATK_COUNT];
    uint8_t n = 0;

    for (uint8_t i = 0; i < ATK_COUNT; i++) {
        if (BOSS_ATK_DATASHEET[i].min_phase <= phase) {
            valid[n++] = i;
            total_w = (uint16_t)(total_w + BOSS_ATK_DATASHEET[i].weight);
        }
    }
    if (n == 0 || total_w == 0)
        return ATK_TWIN_LASER;

    uint16_t r = rand16() & 63u;
    while (r >= total_w)
        r = (uint16_t)(r - total_w);

    for (uint8_t i = 0; i < n; i++) {
        uint8_t idx = valid[i];
        uint8_t w = BOSS_ATK_DATASHEET[idx].weight;
        if (r < w) return idx;
        r = (uint16_t)(r - w);
    }
    return valid[0];
}

static void execute_boss_datasheet_attack(game_t *g, uint32_t now)
{
    const boss_atk_spec_t *spec = &BOSS_ATK_DATASHEET[g->boss_atk_id];
    int left_x  = (int)g->boss_x;
    int mid_x   = (int)g->boss_x + 1;
    int right_x = (int)g->boss_x + 2;
    int fire_y  = (int)g->boss_y + BOSS_H;
    uint8_t cd = spec->cooldown;

    if (g->diff == DIFF_EXTREME) {
        cd = (uint8_t)((cd >> 1) - 4u);
        if (g->boss_hp <= 5u && cd > 12u) cd = (uint8_t)(cd - 4u);
        if (cd < 12u) cd = 12u;
    } else if (g->diff == DIFF_HARD) {
        cd = (cd > 14u) ? (uint8_t)(cd - 12u) : 14u;
        if (g->boss_hp <= g->boss_enrage_hp && cd > 16u)
            cd = (uint8_t)(cd - 6u);
    } else {
        if (g->boss_hp <= g->boss_enrage_hp && cd > 12u)
            cd = (uint8_t)(cd - 10u);
    }
    g->boss_cooldown = cd;

    if (spec->id == ATK_SWOOP_DIVE) {
        g->boss_ai = BOSS_DIVE;
        g->boss_ai_frame = now;
        g->boss_move_frame = now;
        return;
    }

    if (spec->id == ATK_TWIN_LASER) {
        spawn_shot(g, left_x,  fire_y, 0, 1u);
        spawn_shot(g, right_x, fire_y, 0, 1u);
        if (g->diff == DIFF_EXTREME)
            spawn_shot(g, mid_x, fire_y, 0, 1u);
    } else if (spec->id == ATK_AIMED_SNIPE) {
        int hx = POS_X(body_at_offset(g, 0));
        int8_t vx = (hx < mid_x) ? -1 : ((hx > mid_x) ? 1 : 0);
        spawn_shot(g, mid_x, fire_y, vx, 1u);
        if (g->diff == DIFF_EXTREME) {
            spawn_shot(g, left_x,  fire_y, vx, 1u);
            spawn_shot(g, right_x, fire_y, vx, 1u);
        }
    } else if (spec->id == ATK_ZIGZAG_DRIFT) {
        spawn_shot(g, left_x,  fire_y,  1, (uint8_t)(1u | SHOT_ZIGZAG));
        spawn_shot(g, right_x, fire_y, -1, (uint8_t)(1u | SHOT_ZIGZAG));
        if (g->diff == DIFF_EXTREME)
            spawn_shot(g, mid_x, fire_y, (rand16() & 1u) ? 1 : -1,
                       (uint8_t)(1u | SHOT_ZIGZAG));
    } else if (spec->id == ATK_TRIPLE_FAN) {
        spawn_shot(g, left_x,  fire_y, -1, 1u);
        spawn_shot(g, mid_x,   fire_y,  0, 1u);
        spawn_shot(g, right_x, fire_y,  1, 1u);
        if (g->diff == DIFF_EXTREME) {
            spawn_shot(g, left_x,  fire_y, -2, 1u);
            spawn_shot(g, right_x, fire_y,  2, 1u);
        }
    } else {
        spawn_shot(g, left_x,  fire_y, -1, 1u);
        spawn_shot(g, left_x,  fire_y,  0, 1u);
        spawn_shot(g, right_x, fire_y,  0, 1u);
        spawn_shot(g, right_x, fire_y,  1, 1u);
        if (g->diff == DIFF_EXTREME)
            spawn_shot(g, mid_x, fire_y, (rand16() & 1u) ? 1 : -1, 1u);
    }

    g->boss_ai = BOSS_PATROL;
    g->boss_ai_frame = now;
    g->boss_dirty = 1;
}

static void update_boss_random_motion(game_t *g, uint32_t now, uint32_t move_iv)
{
    uint8_t max_hover = (g->diff == DIFF_EXTREME) ? (BOSS_HOVER_MAX_Y + 2)
                      : ((g->diff == DIFF_HARD) ? (BOSS_HOVER_MAX_Y + 1)
                      : BOSS_HOVER_MAX_Y);

    if (g->boss_dir_timer > 0) {
        g->boss_dir_timer--;
    } else {
        uint16_t r = rand16();
        uint8_t choice = (uint8_t)(r & 7u);
        int hx = POS_X(body_at_offset(g, 0));
        int mid_x = (int)g->boss_x + 1;

        g->boss_dir_timer = (g->diff == DIFF_EXTREME)
                          ? (uint8_t)(8u + ((r >> 3) & 15u))
                          : (uint8_t)(14u + ((r >> 3) & 31u));

        if (choice <= 2u) {
            g->boss_dir = -1;
        } else if (choice <= 5u) {
            g->boss_dir = 1;
        } else if (choice == 6u && g->diff != DIFF_EXTREME) {
            g->boss_dir = 0;
        } else {
            g->boss_dir = (hx < mid_x) ? -1 : 1;
            g->boss_target_y = (uint8_t)(BOSS_HOME_Y + ((r >> 8) & 3u));
            if (g->boss_target_y > max_hover)
                g->boss_target_y = max_hover;
        }
    }

    if ((uint32_t)(now - g->boss_move_frame) < move_iv)
        return;
    g->boss_move_frame = now;

    int step = 1;
    uint16_t dash_rng = rand16();

    if (g->diff == DIFF_EXTREME) {
        int boss_bottom = (int)g->boss_y + BOSS_H;
        for (int i = 0; i < MAX_SHOTS; i++) {
            if ((g->shots[i].info & SHOT_TYPE_MASK) == 2u) {
                int sx = (int)g->shots[i].x;
                int sy = (int)g->shots[i].y;
                if (sy >= boss_bottom && sy <= boss_bottom + 6 &&
                    sx >= (int)g->boss_x - 1 && sx <= (int)g->boss_x + BOSS_W) {
                    int space_left = (int)g->boss_x - (PLAY_MIN_X + 1);
                    int space_right = (PLAY_MAX_X - BOSS_W) - (int)g->boss_x;
                    g->boss_dir = (space_right >= space_left) ? 1 : -1;
                    step = 3;
                    trigger_fx(g, (int)g->boss_x + 1, (int)g->boss_y + 1, C_CYAN);
                    break;
                }
            }
        }
    }

    if (step == 1 && g->boss_dir != 0) {
        uint16_t dash_mask = (g->diff == DIFF_EXTREME) ? 3u
                           : ((g->diff == DIFF_HARD) ? 7u : 15u);
        if ((dash_rng & dash_mask) == 0u) {
            step = (g->diff == DIFF_EXTREME) ? 3 : 2;
            trigger_fx(g, (int)g->boss_x + 1, (int)g->boss_y + 1, C_CYAN);
        }
    }

    int next_bx = (int)g->boss_x + dir_mul((int)g->boss_dir, step);
    int next_by = (int)g->boss_y;

    if (next_bx < PLAY_MIN_X + 1) {
        next_bx = PLAY_MIN_X + 1;
        g->boss_dir = 1;
    } else if (next_bx > PLAY_MAX_X - BOSS_W) {
        next_bx = PLAY_MAX_X - BOSS_W;
        g->boss_dir = -1;
    }

    if (next_by < (int)g->boss_target_y) next_by++;
    else if (next_by > (int)g->boss_target_y) next_by--;

    move_boss_to(g, next_bx, next_by);
}

static void update_boss(game_t *g, uint32_t now)
{
    uint32_t move_iv, shot_iv, dive_iv, shield_cd, stun_dur;
    uint16_t head_pos;

    if (!g->boss_active || g->state != ST_PLAY) return;

    if (g->boss_hurt_timer > 0) {
        g->boss_hurt_timer--;
        g->boss_dirty = 1;
    }
    if (g->boss_invuln > 0)
        g->boss_invuln--;

    shield_cd = (g->diff == DIFF_EXTREME) ? 160u
              : ((g->diff == DIFF_HARD) ? 250u : 340u);
    uint8_t shield_hp_thresh = (g->diff == DIFF_EXTREME) ? 8u
                             : ((g->diff == DIFF_HARD) ? 9u : 6u);

    if (!g->boss_shield && g->boss_hp <= shield_hp_thresh &&
        (uint32_t)(now - g->boss_shield_frame) >= shield_cd) {
        g->boss_shield = 1;
        g->boss_shield_frame = now;
        g->boss_dirty = 1;
        g->hud_dirty = 1;
    }

    if (g->diff == DIFF_EXTREME) {
        move_iv = (g->boss_hp <= 5u) ? 4u : 5u;
        shot_iv = 3u;
        dive_iv = 2u;
        stun_dur = 26u;
    } else if (g->diff == DIFF_HARD) {
        move_iv = (g->boss_hp <= g->boss_enrage_hp) ? 6u : 9u;
        shot_iv = 4u;
        dive_iv = 3u;
        stun_dur = 40u;
    } else {
        move_iv = (g->boss_hp <= g->boss_enrage_hp) ? 8u : 12u;
        shot_iv = 5u;
        dive_iv = 4u;
        stun_dur = 54u;
    }

    if (g->boss_ai == BOSS_PATROL) {
        update_boss_random_motion(g, now, move_iv);

        if (g->boss_cooldown > 0) {
            g->boss_cooldown--;
        } else {
            g->boss_atk_id = pick_boss_attack(g);
            g->boss_ai = BOSS_TELEGRAPH;
            g->boss_ai_frame = now;
            g->boss_dirty = 1;
        }
    } else if (g->boss_ai == BOSS_TELEGRAPH) {
        const boss_atk_spec_t *spec = &BOSS_ATK_DATASHEET[g->boss_atk_id];
        uint32_t tele_dur = (uint32_t)spec->telegraph;
        if (g->diff == DIFF_EXTREME) {
            tele_dur >>= 1;
            if (tele_dur < 8u) tele_dur = 8u;
        } else if (g->diff == DIFF_HARD && tele_dur > 12u) {
            tele_dur -= 4u;
        }
        g->boss_dirty = 1;

        if (spec->id == ATK_SWOOP_DIVE &&
            (uint32_t)(now - g->boss_move_frame) >= (g->diff == DIFF_EXTREME ? 3u : 6u)) {
            int hx = POS_X(body_at_offset(g, 0));
            int mid_x = (int)g->boss_x + 1;
            int nx = (int)g->boss_x + ((hx < mid_x) ? -1 : ((hx > mid_x) ? 1 : 0));
            g->boss_move_frame = now;
            if (nx >= PLAY_MIN_X + 1 && nx <= PLAY_MAX_X - BOSS_W)
                move_boss_to(g, nx, (int)g->boss_y);
        }

        if ((uint32_t)(now - g->boss_ai_frame) >= tele_dur)
            execute_boss_datasheet_attack(g, now);
    } else if (g->boss_ai == BOSS_DIVE) {
        int dive_limit = (g->diff == DIFF_EXTREME) ? (BOSS_DIVE_MAX_Y + 2) : BOSS_DIVE_MAX_Y;
        if ((uint32_t)(now - g->boss_move_frame) >= dive_iv) {
            g->boss_move_frame = now;
            if ((int)g->boss_y < dive_limit) {
                move_boss_to(g, (int)g->boss_x, (int)g->boss_y + 1);
            } else {
                g->boss_ai = BOSS_STUN;
                g->boss_ai_frame = now;
                g->boss_dirty = 1;
            }
        }
    } else if (g->boss_ai == BOSS_STUN) {
        g->boss_dirty = 1;
        if ((uint32_t)(now - g->boss_ai_frame) >= stun_dur) {
            g->boss_ai = BOSS_RETREAT;
            g->boss_move_frame = now;
        }
    } else {
        if ((uint32_t)(now - g->boss_move_frame) >= dive_iv) {
            g->boss_move_frame = now;
            if ((int)g->boss_y > BOSS_HOME_Y) {
                move_boss_to(g, (int)g->boss_x, (int)g->boss_y - 1);
            } else {
                g->boss_ai = BOSS_PATROL;
                g->boss_ai_frame = now;
                g->boss_dirty = 1;
            }
        }
    }

    head_pos = body_at_offset(g, 0);
    if (boss_contains(g, head_pos)) {
        if (g->boosting && g->boss_invuln == 0) {
            if (g->boss_shield) {
                g->boss_invuln = 12;
            } else {
                uint8_t dmg = (g->boss_ai == BOSS_STUN) ? 2u : 1u;
                g->boss_ai = BOSS_RETREAT;
                damage_boss(g, dmg, dmg == 2u ? 20 : 10);
                if (g->state != ST_PLAY) return;
            }
        } else if (g->boss_invuln == 0) {
            g->state = ST_GAMEOVER;
            return;
        }
    }

    if ((uint32_t)(now - g->shot_step_frame) >= shot_iv) {
        g->shot_step_frame = now;
        head_pos = body_at_offset(g, 0);

        for (int i = 0; i < MAX_SHOTS; i++) {
            uint8_t sinfo = g->shots[i].info;
            uint8_t stype = sinfo & SHOT_TYPE_MASK;
            int nx, ny;
            uint16_t old_p, new_p;

            if (stype == 0u) continue;

            old_p = POS(g->shots[i].x, g->shots[i].y);

            if (stype == 2u) {
                ny = (int)g->shots[i].y - 1;
                nx = (int)g->shots[i].x;
                if (ny < PLAY_MIN_Y) {
                    g->shots[i].info = 0;
                    restore_cell_object(g, old_p);
                    continue;
                }

                int clashed = 0;
                for (int j = 0; j < MAX_SHOTS; j++) {
                    if ((g->shots[j].info & SHOT_TYPE_MASK) == 1u &&
                        (int)g->shots[j].x == nx &&
                        ((int)g->shots[j].y == ny || (int)g->shots[j].y == ny + 1)) {
                        uint16_t bp = POS(g->shots[j].x, g->shots[j].y);
                        g->shots[i].info = 0;
                        g->shots[j].info = 0;
                        restore_cell_object(g, old_p);
                        restore_cell_object(g, bp);
                        clashed = 1;
                        break;
                    }
                }
                if (clashed) {
                    g->score += 4;
                    g->hud_dirty = 1;
                    trigger_fx(g, nx, ny, C_CYAN);
                    continue;
                }

                g->shots[i].y = (uint8_t)ny;
                restore_cell_object(g, old_p);

                if (boss_contains_xy(g, nx, ny)) {
                    g->shots[i].info = 0;
                    if (g->boss_shield) {
                        break_boss_shield(g, 6);
                    } else if (g->boss_invuln == 0) {
                        damage_boss(g, 1, 12);
                        if (g->state != ST_PLAY) return;
                    }
                } else {
                    draw_shot_cell(nx, ny, sinfo);
                }
            } else {
                sinfo = (uint8_t)(sinfo + SHOT_AGE_INC);
                if ((sinfo & SHOT_ZIGZAG) &&
                    (((sinfo >> SHOT_AGE_SHIFT) & 3u) == 0u)) {
                    g->shots[i].vx = (int8_t)(-g->shots[i].vx);
                }
                g->shots[i].info = sinfo;

                ny = (int)g->shots[i].y + 1;
                nx = (int)g->shots[i].x + (int)g->shots[i].vx;
                if (nx < PLAY_MIN_X) {
                    nx = PLAY_MIN_X + 1;
                    g->shots[i].vx = 1;
                } else if (nx > PLAY_MAX_X) {
                    nx = PLAY_MAX_X - 1;
                    g->shots[i].vx = -1;
                }

                if (ny > PLAY_MAX_Y) {
                    g->shots[i].info = 0;
                    restore_cell_object(g, old_p);
                    continue;
                }

                int clashed = 0;
                for (int j = 0; j < MAX_SHOTS; j++) {
                    if ((g->shots[j].info & SHOT_TYPE_MASK) == 2u &&
                        (int)g->shots[j].x == nx &&
                        ((int)g->shots[j].y == ny || (int)g->shots[j].y == ny - 1)) {
                        uint16_t pp = POS(g->shots[j].x, g->shots[j].y);
                        g->shots[i].info = 0;
                        g->shots[j].info = 0;
                        restore_cell_object(g, old_p);
                        restore_cell_object(g, pp);
                        clashed = 1;
                        break;
                    }
                }
                if (clashed) {
                    g->score += 4;
                    g->hud_dirty = 1;
                    trigger_fx(g, nx, ny, C_CYAN);
                    continue;
                }

                g->shots[i].x = (uint8_t)nx;
                g->shots[i].y = (uint8_t)ny;
                restore_cell_object(g, old_p);
                new_p = POS(nx, ny);

                if (new_p == head_pos) {
                    if (g->boosting) {
                        g->shots[i].info = 2u;
                        g->shots[i].vx = 0;
                        g->score += 3;
                        g->hud_dirty = 1;
                        draw_shot_cell(nx, ny, 2u);
                    } else if (g->boss_invuln == 0) {
                        g->shots[i].info = 0;
                        g->state = ST_GAMEOVER;
                        return;
                    }
                } else if (bit_test(g->occ, new_p)) {
                    g->shots[i].info = 0;
                    if (!g->boosting && g->length > START_LENGTH) {
                        uint16_t tail_c = body_at_offset(g, (int)g->length - 1);
                        bit_clr(g->occ, tail_c);
                        erase_cell(tail_c);
                        g->length--;
                    }
                } else {
                    draw_shot_cell(nx, ny, sinfo);
                }
            }
        }
    }
}


static void start_new_game(game_t *g)
{
    const int start_x = GRID_W / 2 - 4;
    const int start_y = (PLAY_MIN_Y + PLAY_MAX_Y) / 2 + 3;
    uint32_t now = frame_count();

    if (g->mode != MODE_BOSS)
        g->diff = DIFF_NORMAL;

    g->state = ST_PLAY;
    g->direction = DIR_RIGHT;
    g->head = START_LENGTH - 1;
    g->length = START_LENGTH;
    g->score = 0;
    g->cur_level = 1;
    g->combo = 1;
    g->max_combo = 1;
    g->last_eat_frame = 0;

    if (g->mode == MODE_BOSS && g->diff == DIFF_EXTREME) {
        g->energy = 6u;
        g->base_interval = 6u;
        g->min_interval = 3u;
    } else if (g->mode == MODE_BOSS && g->diff == DIFF_HARD) {
        g->energy = 8u;
        g->base_interval = 7u;
        g->min_interval = 3u;
    } else {
        g->energy = 10u;
        g->base_interval = 8u;
        g->min_interval = 4u;
    }

    g->boosting = 0;
    g->prev_boosting = 0;
    g->last_drain_frame = now;
    g->move_interval = g->base_interval;
    g->step_interval = g->base_interval;
    g->turn_locked = 0;
    g->moved = 0;
    g->grew = 0;
    g->tail_vacated = 0;
    g->hud_dirty = 1;
    g->food_dirty = 0;
    g->item_dirty = 0;
    g->won = 0;
    g->item_type = ITEM_NONE;
    g->item_expired = 0;
    g->erase_n = 0;
    g->last_move_frame = now;

    bit_zero(g->occ);
    for (int i = 0; i < START_LENGTH; i++) {
        uint16_t p = POS(start_x - (START_LENGTH - 1 - i), start_y);
        g->body[i] = p;
        bit_set(g->occ, p);
    }

    setup_stage(g);
    place_food(g);
}

static int is_opposite(direction_t a, direction_t b)
{
    return ((a == DIR_UP && b == DIR_DOWN) || (a == DIR_DOWN && b == DIR_UP) ||
            (a == DIR_LEFT && b == DIR_RIGHT) || (a == DIR_RIGHT && b == DIR_LEFT));
}

static void request_direction(game_t *g, direction_t d)
{
    if (!g->turn_locked && !is_opposite(g->direction, d) && d != g->direction) {
        g->direction = d;
        g->turn_locked = 1;
    }
}

static void cycle_mode(game_t *g, int delta)
{
    int m = (int)g->mode + delta;
    if (m < 0) m = MODE_COUNT - 1;
    if (m >= MODE_COUNT) m = 0;
    g->mode = (play_mode_t)m;
    g->menu_picked = 1;
    g->menu_dirty = 1;
}

static void cycle_diff(game_t *g, int delta)
{
    int d = (int)g->diff + delta;
    if (d < 0) d = DIFF_COUNT - 1;
    if (d >= DIFF_COUNT) d = 0;
    g->diff = (difficulty_t)d;
    g->menu_dirty = 1;
}

static void game_init(game_t *g)
{
    g->state = ST_MENU;
    g->mode = MODE_BOSS;
    g->diff = DIFF_NORMAL;
    g->score = 0;
    g->best_score = 0;
    g->cur_level = 1;
    g->length = 0;
    g->obstacle_count = 0;
    g->obs_dirty = 0;
    g->item_type = ITEM_NONE;
    g->item_expired = 0;
    g->boss_active = 0;
    g->fx_timer = 0;
    g->spark_timer = 0;
    g->menu_dirty = 0;
    g->menu_picked = 0;
    g->hud_dirty = 0;
    g->food_dirty = 0;
    g->item_dirty = 0;
    g->keyboard_monitor = 0;
    g->moved = 0;
    g->tail_vacated = 0;
    g->erase_n = 0;
    g->seg_cache = -1;
    bit_zero(g->occ);
    bit_zero(g->blk);
    last_drawn_state = (state_t)255;
}

static void game_input(game_t *g)
{
    if (key_pressed(KEY_F1)) {
        g->keyboard_monitor = (uint8_t)!g->keyboard_monitor;
        g->seg_cache = -1;
    }

    if (g->state == ST_MENU) {
        if (key_pressed(KEY_LEFT) || key_pressed(KEY_A))
            cycle_mode(g, -1);
        else if (key_pressed(KEY_RIGHT) || key_pressed(KEY_D))
            cycle_mode(g, 1);

        if (key_pressed(KEY_ENTER) || key_pressed(KEY_SPACE)) {
            if (g->mode == MODE_BOSS) {
                g->state = ST_BOSS_DIFF;
                g->menu_dirty = 1;
            } else {
                start_new_game(g);
            }
        }
        return;
    }

    if (g->state == ST_BOSS_DIFF) {
        if (key_pressed(KEY_UP) || key_pressed(KEY_W) ||
            key_pressed(KEY_LEFT) || key_pressed(KEY_A))
            cycle_diff(g, -1);
        else if (key_pressed(KEY_DOWN) || key_pressed(KEY_S) ||
                 key_pressed(KEY_RIGHT) || key_pressed(KEY_D))
            cycle_diff(g, 1);

        if (key_pressed(KEY_ENTER) || key_pressed(KEY_SPACE))
            start_new_game(g);
        else if (key_pressed(KEY_ESC)) {
            g->state = ST_MENU;
            g->menu_picked = 0;
            g->menu_dirty = 1;
        }
        return;
    }

    if (g->state == ST_PAUSE) {
        if (key_pressed(KEY_P) || key_pressed(KEY_ENTER)) {
            uint32_t now = frame_count();
            g->state = ST_PLAY;
            g->last_move_frame = now;
            g->last_drain_frame = now;
            g->boss_move_frame = now;
            g->boss_ai_frame = now;
            g->boss_shield_frame = now;
            g->shot_step_frame = now;
        } else if (key_pressed(KEY_ESC)) {
            g->state = ST_MENU;
            g->menu_picked = 0;
            g->menu_dirty = 1;
        }
        return;
    }

    if (g->state == ST_GAMEOVER) {
        if (key_pressed(KEY_ENTER) || key_pressed(KEY_SPACE))
            start_new_game(g);
        else if (key_pressed(KEY_ESC)) {
            g->state = ST_MENU;
            g->menu_picked = 0;
            g->menu_dirty = 1;
        }
        return;
    }

    if (key_pressed(KEY_P)) { g->state = ST_PAUSE; return; }
    if (key_pressed(KEY_ESC)) {
        g->state = ST_MENU;
        g->menu_picked = 0;
        g->menu_dirty = 1;
        return;
    }

    if (key_pressed(KEY_ENTER))
        fire_player_plasma(g);

    if (key_down(KEY_UP) || key_down(KEY_W))
        request_direction(g, DIR_UP);
    else if (key_down(KEY_DOWN) || key_down(KEY_S))
        request_direction(g, DIR_DOWN);
    else if (key_down(KEY_LEFT) || key_down(KEY_A))
        request_direction(g, DIR_LEFT);
    else if (key_down(KEY_RIGHT) || key_down(KEY_D))
        request_direction(g, DIR_RIGHT);

    g->boosting = (key_down(KEY_SPACE) && g->energy > 0) ? 1u : 0u;
}

static void game_update(game_t *g)
{
    uint32_t now;
    uint16_t head_pos, tail_pos, next_pos;
    int nx, ny, dx = 0, dy = 0;
    int eat_food, hit_item, grow;
    uint8_t cur_iv, new_level;

    g->moved = 0;
    if (g->state != ST_PLAY)
        return;

    now = frame_count();

    if (g->combo > 1 && (uint32_t)(now - g->last_eat_frame) >= COMBO_WINDOW) {
        g->combo = 1;
        g->hud_dirty = 1;
    }

    if (g->boosting) {
        if ((uint32_t)(now - g->last_drain_frame) >= BOOST_DRAIN_FRAMES) {
            g->last_drain_frame = now;
            if (g->energy > 0) {
                g->energy--;
                g->hud_dirty = 1;
            }
            if (g->energy == 0)
                g->boosting = 0;
        }
    } else {
        g->last_drain_frame = now;
    }

    if (g->item_type != ITEM_NONE &&
        (uint32_t)(now - g->item_birth_frame) >= ITEM_DURATION) {
        g->item_expired_pos = g->item_pos;
        g->item_expired = 1;
        g->item_type = ITEM_NONE;
    }

    update_boss(g, now);
    if (g->state != ST_PLAY)
        return;

    cur_iv = effective_interval(g);
    if ((uint32_t)(now - g->last_move_frame) < cur_iv)
        return;

    g->last_move_frame = now;
    g->step_interval = cur_iv;
    g->turn_locked = 0;

    head_pos = body_at_offset(g, 0);
    tail_pos = body_at_offset(g, (int)g->length - 1);
    nx = POS_X(head_pos);
    ny = POS_Y(head_pos);

    if (g->direction == DIR_UP) dy = -1;
    else if (g->direction == DIR_DOWN) dy = 1;
    else if (g->direction == DIR_LEFT) dx = -1;
    else dx = 1;

    nx += dx;
    ny += dy;

    if (nx < PLAY_MIN_X || nx > PLAY_MAX_X || ny < PLAY_MIN_Y || ny > PLAY_MAX_Y) {
        if (g->mode != MODE_WRAP) {
            g->state = ST_GAMEOVER;
            return;
        }
        if (nx < PLAY_MIN_X) nx = PLAY_MAX_X;
        else if (nx > PLAY_MAX_X) nx = PLAY_MIN_X;
        if (ny < PLAY_MIN_Y) ny = PLAY_MAX_Y;
        else if (ny > PLAY_MAX_Y) ny = PLAY_MIN_Y;
    }

    next_pos = POS(nx, ny);

    if (boss_contains(g, next_pos)) {
        if (g->boosting && g->boss_invuln == 0) {
            g->direction = bounce_from_boss(g, head_pos);
            if (g->boss_shield) {
                g->boss_invuln = 12;
            } else {
                uint8_t dmg = (g->boss_ai == BOSS_STUN) ? 2u : 1u;
                if (g->boss_ai == BOSS_STUN) g->boss_ai = BOSS_RETREAT;
                damage_boss(g, dmg, dmg == 2u ? 20 : 10);
            }
            return;
        }
        if (g->boss_invuln == 0) {
            g->state = ST_GAMEOVER;
            return;
        }
        return;
    }

    if (bit_test(g->blk, next_pos)) {
        g->state = ST_GAMEOVER;
        return;
    }

    for (int i = 0; i < MAX_SHOTS; i++) {
        if ((g->shots[i].info & SHOT_TYPE_MASK) == 1u &&
            POS(g->shots[i].x, g->shots[i].y) == next_pos) {
            if (g->boosting) {
                g->shots[i].info = 2u;
                g->shots[i].vx = 0;
                g->score += 3;
                g->hud_dirty = 1;
                draw_shot_cell(g->shots[i].x, g->shots[i].y, 2u);
            } else if (g->boss_invuln == 0) {
                g->shots[i].info = 0;
                g->state = ST_GAMEOVER;
                return;
            }
        }
    }

    eat_food = (next_pos == g->food);
    hit_item = (g->item_type != ITEM_NONE && next_pos == g->item_pos);
    grow = (eat_food || (hit_item && g->item_type == ITEM_FEVER)) &&
           (g->length < MAX_LEN);

    if (hit_item && g->item_type == ITEM_MINE && !g->boosting) {
        g->state = ST_GAMEOVER;
        return;
    }

    if (bit_test(g->occ, next_pos) && (grow || next_pos != tail_pos)) {
        g->state = ST_GAMEOVER;
        return;
    }

    g->old_head_pos = head_pos;
    g->old_tail_pos = tail_pos;
    g->tail_vacated = (uint8_t)!grow;
    if (!grow)
        bit_clr(g->occ, tail_pos);
    g->head = (uint16_t)((g->head + 1) & RING_MASK);
    g->body[g->head] = next_pos;
    bit_set(g->occ, next_pos);
    g->grew = (uint8_t)grow;
    if (grow)
        g->length++;

    if (eat_food) {
        uint8_t egain = (g->mode == MODE_BOSS && g->diff != DIFF_NORMAL) ? 2u : 3u;
        if (g->last_eat_frame != 0 &&
            (uint32_t)(now - g->last_eat_frame) < COMBO_WINDOW) {
            if (g->combo < MAX_COMBO) g->combo++;
        } else {
            g->combo = 1;
        }
        if (g->combo > g->max_combo) g->max_combo = g->combo;
        g->last_eat_frame = now;

        {
            int pts = (int)g->combo;
            if (g->boosting) pts <<= 1;
            g->score += pts;
        }
        g->energy = (g->energy + egain > MAX_ENERGY)
                  ? MAX_ENERGY : (uint8_t)(g->energy + egain);

        if (g->mode == MODE_BOSS && g->boosting && g->boss_invuln == 0) {
            if (g->boss_shield) break_boss_shield(g, 5);
            else damage_boss(g, 1, 8);
            if (g->state != ST_PLAY) return;
        }

        maybe_spawn_item(g);
        place_food(g);
        g->hud_dirty = 1;
    }

    if (hit_item) {
        if (g->item_type == ITEM_FEVER) {
            g->score += (g->boosting ? 10 : 5);
            g->energy = MAX_ENERGY;

            if (g->mode == MODE_BOSS && g->boss_active) {
                for (int i = 0; i < MAX_SHOTS; i++) {
                    if ((g->shots[i].info & SHOT_TYPE_MASK) == 1u) {
                        uint16_t sp = POS(g->shots[i].x, g->shots[i].y);
                        g->shots[i].info = 0;
                        restore_cell_object(g, sp);
                    }
                }
                if (g->diff == DIFF_EXTREME) {
                    if (g->boss_shield) break_boss_shield(g, 8);
                    else damage_boss(g, 1, 15);
                } else {
                    g->boss_shield = 0;
                    damage_boss(g, 2, 15);
                }
                if (g->state != ST_PLAY) return;
            }
        } else if (g->item_type == ITEM_TRIM) {
            int k = 0;
            g->score += 3;
            while (k < 3 && g->length > START_LENGTH) {
                uint16_t cell = body_at_offset(g, (int)g->length - 1);
                bit_clr(g->occ, cell);
                g->erase_list[g->erase_n++] = cell;
                g->length--;
                k++;
            }
            if (k > 0)
                g->erase_list[g->erase_n++] = g->old_tail_pos;
        } else {
            g->score += 4;
            g->energy = (g->energy + 2 > MAX_ENERGY) ? MAX_ENERGY : (uint8_t)(g->energy + 2);
            trigger_fx(g, nx, ny, C_GOLD);
        }
        g->item_type = ITEM_NONE;
        g->hud_dirty = 1;
    }

    new_level = (uint8_t)level_for_score(g->score);
    if (new_level > g->cur_level) {
        g->cur_level = new_level;
        g->hud_dirty = 1;
        if (g->mode == MODE_CHALLENGE)
            spawn_single_obstacle(g, 4, 1);
    }

    if (g->score > g->best_score)
        g->best_score = g->score;
    g->move_interval = interval_for_score(g, g->score);
    g->moved = 1;
}

static void draw_menu(const game_t *g)
{
    uint8_t sel_col = g->menu_picked ? C_SNAKE_ALT : C_GOLD;

    fb_clear(C_BG);

    fb_rect(0, 0, SCREEN_W, 12, C_PANEL);
    fb_rect(0, 12, SCREEN_W, 1, C_BORDER);
    fb_text(6, 4, GROUP_NAME, C_CYAN);
    fb_text(108, 4, "BEST", C_GOLD);
    fb_number(130, 4, g->best_score, C_WHITE);

    fb_frame(4, 15, SCREEN_W - 8, SCREEN_H - 19, C_BORDER_DARK);
    fb_frame(5, 16, SCREEN_W - 10, SCREEN_H - 21, C_BORDER);

    draw_center_shadow(21, "OVERDRIVE", C_GOLD, 2);
    draw_center(34, "SNAKE EVOLUTION", C_SNAKE_ALT, 1);

    fb_rect(14, 43, 132, 32, C_PANEL);
    fb_frame(14, 43, 132, 32, C_BORDER_DARK);

    draw_center(47, "SELECT MODE", C_CYAN, 1);

    fb_rect(22, 55, 116, 11, C_BG);
    fb_frame(22, 55, 116, 11, sel_col);
    fb_text(27, 58, "<", sel_col);
    draw_center(58, mode_name(g->mode), g->menu_picked ? C_SNAKE_ALT : C_WHITE, 1);
    fb_text(130, 58, ">", sel_col);

    draw_center(68, mode_description(g->mode), sel_col, 1);

    fb_rect(30, 80, 100, 13, C_GOLD);
    fb_frame(30, 80, 100, 13, C_WHITE);
    draw_center(84, "ENTER : PLAY", C_BG, 1);

    draw_center(97, "A/D MODE   SPC BOOST", C_CYAN, 1);
    draw_center(105, "WASD MOVE  ENT SHOT", C_WHITE, 1);
}

static void draw_boss_diff(const game_t *g)
{
    fb_clear(C_BG);
    fb_frame(6, 6, SCREEN_W - 12, SCREEN_H - 12, C_BORDER_DARK);
    fb_frame(8, 8, SCREEN_W - 16, SCREEN_H - 16, C_BORDER);

    draw_center(13, "BOSS MODE", C_ORANGE, 1);
    draw_center(22, "SELECT DIFFICULTY", C_WHITE, 1);

    for (int i = 0; i < DIFF_COUNT; i++) {
        int by = 32 + (i << 4) + (i << 1); 
        int selected = ((int)g->diff == i);
        uint8_t col = selected ? C_SNAKE_ALT : C_GOLD;
        uint8_t bg  = selected ? C_PANEL : C_BG;
        uint8_t sub = selected ? C_WHITE : C_DIM;

        fb_rect(18, by, 124, 16, bg);
        fb_frame(18, by, 124, 16, col);
        if (selected) {
            fb_text(23, by + 2, ">", C_SNAKE_ALT);
            fb_text(133, by + 2, "<", C_SNAKE_ALT);
        }
        draw_center(by + 2, diff_name((difficulty_t)i), col, 1);
        draw_center(by + 9, diff_desc((difficulty_t)i), sub, 1);
    }

    draw_center(89, "W/S SELECT   ENT START", C_CYAN, 1);
    draw_center(98, "ESC : BACK", C_WHITE, 1);
}

static void draw_pause(void)
{
    fb_rect(22, 30, 116, 60, C_BG);
    fb_frame(22, 30, 116, 60, C_BORDER_DARK);
    fb_frame(24, 32, 112, 56, C_BORDER);

    draw_center_shadow(39, "PAUSED", C_GOLD, 2);
    fb_rect(36, 53, 88, 1, C_DIM);
    draw_center(59, "P : RESUME", C_SNAKE_ALT, 1);
    draw_center(69, "ENT SHOT / SPC BOOST", C_CYAN, 1);
    draw_center(79, "ESC : MENU", C_WHITE, 1);
}

static void draw_gameover(const game_t *g)
{
    fb_clear(C_BG);
    fb_frame(6, 6, SCREEN_W - 12, SCREEN_H - 12, C_BORDER_DARK);
    fb_frame(8, 8, SCREEN_W - 16, SCREEN_H - 16, g->won ? C_GOLD : C_FOOD);

    if (g->won)
        draw_center_shadow(16, "YOU WIN!", C_GOLD, 2);
    else
        draw_center_shadow(16, "GAME OVER", C_FOOD, 2);

    if (g->mode == MODE_BOSS) {
        const char *mstr = mode_name(g->mode);
        const char *dstr = diff_name(g->diff);
        int mw = fb_text_width(mstr, 1);
        int dw = fb_text_width(dstr, 1);
        int total_w = mw + 12 + dw;
        int sx = (SCREEN_W - total_w) >> 1;
        fb_text(sx, 31, mstr, C_CYAN);
        fb_text(sx + mw + 4, 31, "-", C_DIM);
        fb_text(sx + mw + 12, 31, dstr, C_SNAKE_ALT);
    } else {
        draw_center(31, mode_name(g->mode), C_CYAN, 1);
    }

    fb_rect(22, 40, 116, 33, C_PANEL);
    fb_frame(22, 40, 116, 33, C_BORDER_DARK);

    fb_text(30, 45, "SCORE", C_WHITE);
    fb_number(104, 45, g->score, C_GOLD);

    fb_text(30, 54, "BEST", C_CYAN);
    fb_number(104, 54, g->best_score, C_WHITE);

    fb_text(30, 63, "MAX COMBO", C_SNAKE_ALT);
    {
        char cb[3] = { 'X', (char)('0' + g->max_combo), 0 };
        fb_text(104, 63, cb, C_GOLD);
    }

    fb_rect(26, 78, 108, 13, C_SNAKE_ALT);
    fb_frame(26, 78, 108, 13, C_WHITE);
    draw_center(82, "ENTER : RETRY", C_BG, 1);

    draw_center(97, "ESC : MAIN MENU", C_WHITE, 1);
}


static void draw_full_game(const game_t *g)
{
    draw_playfield_background(g);
    for (int i = 0; i < (int)g->obstacle_count; i++)
        draw_obstacle(g->obstacles[i]);
    draw_boss(g);
    for (int i = 0; i < MAX_SHOTS; i++)
        if ((g->shots[i].info & SHOT_TYPE_MASK) != 0u)
            draw_shot_cell(g->shots[i].x, g->shots[i].y, g->shots[i].info);
    draw_food(g->food);
    draw_tactical_item(g);

    anim.head_slide = 0;
    anim.tail_slide = 0;
    anim.off = 4;
    draw_snake_all(g);
    draw_hud(g);
}

static void draw_animated_game(game_t *g)
{
    uint32_t now = frame_count();
    int recolor = 0;

    if (g->boosting != g->prev_boosting) {
        draw_arena_border(g);
        g->prev_boosting = g->boosting;
        g->hud_dirty = 1;
        recolor = 1;
    }

    if (g->moved) {
        advance_anim(g, 4);
        start_anim(g);
        g->moved = 0;
    }

    if (g->item_expired) {
        erase_cell(g->item_expired_pos);
        g->item_expired = 0;
    }

    if (g->obs_dirty) {
        draw_obstacle(g->obstacles[g->obs_dirty_idx]);
        g->obs_dirty = 0;
    }

    if (recolor)
        draw_snake_all(g);

    if (anim.off < 4) {
        uint8_t interval = g->step_interval;
        uint32_t step = (uint32_t)(now - g->last_move_frame) + 1u;
        if (interval < 1) interval = 1;
        if (interval > 8) interval = 8;
        if (step > interval) step = interval;
        advance_anim(g, ANIM_OFF[interval][step]);
    }

    if (g->spark_timer > 0) {
        g->spark_timer--;
        if (g->spark_timer == 0) {
            restore_cell_object(g, g->spark_pos);
        } else if (!bit_test(g->occ, g->spark_pos)) {
            int sx = (POS_X(g->spark_pos) << 2) + 1;
            int sy = (POS_Y(g->spark_pos) << 2) + 1;
            fb_rect(sx, sy, 2, 2, (g->spark_timer & 1u) ? C_WHITE : C_GOLD);
        }
    }

    if (g->fx_timer > 0) {
        g->fx_timer--;
        if (g->fx_timer == 0)
            clear_fx(g);
        else
            draw_fx(g);
    }

    if (g->boss_active && g->boss_dirty) {
        draw_boss(g);
        g->boss_dirty = 0;
    }

    if (g->food_dirty) {
        draw_food(g->food);
        g->food_dirty = 0;
    }
    if (g->item_dirty || (now & 7u) == 0u) {
        draw_tactical_item(g);
        g->item_dirty = 0;
    }

    if (g->hud_dirty) {
        draw_hud(g);
        g->hud_dirty = 0;
    }
}

static void game_draw(game_t *g)
{
    if (g->state != last_drawn_state) {
        if (g->state == ST_MENU)
            draw_menu(g);
        else if (g->state == ST_BOSS_DIFF)
            draw_boss_diff(g);
        else if (g->state == ST_PLAY)
            draw_full_game(g);
        else if (g->state == ST_PAUSE)
            draw_pause();
        else
            draw_gameover(g);

        last_drawn_state = g->state;
        g->menu_dirty = 0;
        g->hud_dirty = 0;
        g->food_dirty = 0;
        g->item_dirty = 0;
        g->obs_dirty = 0;
        g->boss_dirty = 0;
        g->moved = 0;
        g->item_expired = 0;
        g->erase_n = 0;
        return;
    }

    if (g->state == ST_MENU) {
        if (g->menu_dirty) {
            draw_menu(g);
            g->menu_dirty = 0;
        }
        return;
    }

    if (g->state == ST_BOSS_DIFF) {
        if (g->menu_dirty) {
            draw_boss_diff(g);
            g->menu_dirty = 0;
        }
        return;
    }

    if (g->state == ST_PLAY)
        draw_animated_game(g);
}

int main(void)
{
    hal_init();
    game_init(&game);

    for (;;) {
        wait_vsync();
        game_input(&game);
        game_update(&game);
        game_draw(&game);
        update_board_io(&game);
    }
}