#include <pebble.h>

enum { TASK_COUNT = 3, LABEL_SIZE = 25, LOG_KEY = 1, TITLE_KEY = 10 };
typedef struct { uint32_t current, previous, can_undo; } TaskLog;
static TaskLog logs[TASK_COUNT];
static char names[TASK_COUNT][LABEL_SIZE] = {"Fed the dog", "Watered plants", "Changed filter"};
static Window *window;
static Layer *screen;
static int selected;
#if FIXTURE
static uint32_t preview_epoch;
#endif

static time_t now(void) {
#if FIXTURE
  if (preview_epoch) return preview_epoch;
#endif
  return time(NULL);
}

static bool save_log(int index, TaskLog entry) {
  if (persist_write_data(LOG_KEY + index, &entry, sizeof(entry)) != (int)sizeof(entry)) return false;
  logs[index] = entry;
  layer_mark_dirty(screen);
  return true;
}

static void select_up(ClickRecognizerRef click, void *context) {
  (void)click; (void)context;
  selected = (selected + TASK_COUNT - 1) % TASK_COUNT;
  layer_mark_dirty(screen);
}

static void select_down(ClickRecognizerRef click, void *context) {
  (void)click; (void)context;
  selected = (selected + 1) % TASK_COUNT;
  layer_mark_dirty(screen);
}

static void record(ClickRecognizerRef click, void *context) {
  (void)click; (void)context;
  TaskLog current = logs[selected];
  uint32_t timestamp = now();
  if (timestamp != current.current && save_log(selected, (TaskLog){timestamp, current.current, 1})) vibes_short_pulse();
}

static void undo(ClickRecognizerRef click, void *context) {
  (void)click; (void)context;
  TaskLog current = logs[selected];
  if (current.can_undo && save_log(selected, (TaskLog){current.previous, 0, 0})) vibes_short_pulse();
}

static void buttons(void *context) {
  (void)context;
  window_single_click_subscribe(BUTTON_ID_UP, select_up);
  window_single_click_subscribe(BUTTON_ID_DOWN, select_down);
  window_single_click_subscribe(BUTTON_ID_SELECT, record);
  window_long_click_subscribe(BUTTON_ID_SELECT, 750, undo, NULL);
}

static void elapsed(uint32_t timestamp, time_t current, char *text, size_t size) {
  if (!timestamp) { snprintf(text, size, "Never logged"); return; }
  uint32_t now = (uint32_t)current;
  uint32_t delta = now > timestamp ? now - timestamp : 0;
  if (delta < 60) snprintf(text, size, "Just now");
  else if (delta < 3600) snprintf(text, size, "%lum ago", (unsigned long)(delta / 60));
  else if (delta < 86400) snprintf(text, size, "%luh ago", (unsigned long)(delta / 3600));
  else snprintf(text, size, "%lud ago", (unsigned long)(delta / 86400));
}

static void exact_time(uint32_t timestamp, char *value, size_t size) {
  value[0] = 0;
  if (!timestamp) return;
  time_t value_time = timestamp;
  struct tm *logged = localtime(&value_time);
  if (!logged) return;
  bool use24 = clock_is_24h_style();
  strftime(value, size, use24 ? "%H:%M" : "%I:%M %p", logged);
  if (!use24 && value[0] == '0') memmove(value, value + 1, strlen(value));
}

static void label(GContext *ctx, const char *value, const char *font, GRect box,
                  GTextAlignment alignment, GColor color) {
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, value, fonts_get_system_font(font), box,
                     GTextOverflowModeTrailingEllipsis, alignment, NULL);
}

static void draw(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  int w = bounds.size.w, h = bounds.size.h;
  bool compact = w <= 180;
  bool round = PBL_IF_ROUND_ELSE(true, false);
  int x = round ? (compact ? 22 : 32) : compact ? 9 : 13;
  int top = round ? (compact ? 14 : 22) : compact ? 6 : 10;
  int card = top + (compact ? 23 : 29);
  int card_height = compact ? 48 : 65;
  int row_height = compact ? 27 : 38;
  int list_y = card + card_height + 3;
  GColor bg = PBL_IF_COLOR_ELSE(GColorBlack, GColorWhite);
  GColor ink = PBL_IF_COLOR_ELSE(GColorWhite, GColorBlack);
  GColor hint = PBL_IF_COLOR_ELSE(GColorLightGray, GColorBlack);
  GColor panel = PBL_IF_COLOR_ELSE(GColorIcterine, GColorBlack);
  GColor selection_ink = PBL_IF_COLOR_ELSE(GColorBlack, GColorWhite);
  const char *small = compact ? FONT_KEY_GOTHIC_14 : FONT_KEY_GOTHIC_18;
  const char *title = compact ? FONT_KEY_GOTHIC_14_BOLD : FONT_KEY_GOTHIC_18_BOLD;
  time_t current = now();
  graphics_context_set_fill_color(ctx, bg);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  label(ctx, "LAST DONE", title, GRect(x, top, w - 2*x, 22), round ? GTextAlignmentCenter : GTextAlignmentLeft, ink);
  if (!round) {
    char index[8];
    snprintf(index, sizeof(index), "%d/3", selected + 1);
    label(ctx, index, FONT_KEY_GOTHIC_14, GRect(w-x-28, top+1, 28, 19), GTextAlignmentRight, hint);
  }

  char duration[24], exact[16];
  elapsed(logs[selected].current, current, duration, sizeof(duration));
  exact_time(logs[selected].current, exact, sizeof(exact));
  graphics_context_set_fill_color(ctx, panel);
  graphics_fill_rect(ctx, GRect(x, card, w-2*x, card_height), 5, GCornersAll);
  label(ctx, names[selected], title, GRect(x+7, card+3, w-2*x-14, 21), GTextAlignmentLeft, selection_ink);
  int exact_width = exact[0] ? (compact ? 47 : 58) : 0;
  if (round && compact && exact[0]) exact_width=46;
  label(ctx, duration, compact ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_28_BOLD,
        GRect(x+7, card+(compact ? 20 : 24), w-2*x-14-exact_width, compact ? 25 : 35),
        GTextAlignmentLeft, selection_ink);
  if (exact[0]) label(ctx, exact, small,
        GRect(w-x-exact_width-6, card+(compact ? 24 : 34), exact_width, 21),
        GTextAlignmentRight, selection_ink);

  int ry = list_y;
  for (int i=0; i<TASK_COUNT; ++i) {
    if (i == selected) continue;
    int inset=round && compact && ry>110 ? x+10 : x;
    elapsed(logs[i].current, current, duration, sizeof(duration));
    label(ctx, names[i], title, GRect(inset+1,ry,w-2*inset-2,21),GTextAlignmentLeft,ink);
    label(ctx, duration, small, GRect(inset+1,ry+(compact ? 13 : 17),w-2*inset-2,20),GTextAlignmentLeft,hint);
    ry += row_height;
  }
  label(ctx,"SELECT TO LOG",FONT_KEY_GOTHIC_14_BOLD,GRect(0,h-(round ? (compact?30:32) : 24),w,20),GTextAlignmentCenter,ink);
}

static void settings(DictionaryIterator *iter, void *context) {
  (void)context;
  const uint32_t keys[] = { MESSAGE_KEY_TaskOne, MESSAGE_KEY_TaskTwo, MESSAGE_KEY_TaskThree };
  for (int i=0; i<TASK_COUNT; ++i) {
    Tuple *value = dict_find(iter, keys[i]);
    if (!value || value->type != TUPLE_CSTRING || !value->value->cstring[0]) continue;
    const char *source = value->value->cstring;
    size_t length = strlen(source);
    if (length >= LABEL_SIZE) {
      length = LABEL_SIZE-1;
      while (length && ((unsigned char)source[length] & 0xc0) == 0x80) --length;
    }
    char title[LABEL_SIZE];
    memcpy(title, source, length);
    title[length] = 0;
    if (persist_write_string(TITLE_KEY+i,title) > 0) memcpy(names[i], title, length+1);
  }
#if FIXTURE
  Tuple *clock = dict_find(iter, 11000);
  if (clock && clock->type == TUPLE_INT) preview_epoch = clock->value->uint32;
  for (int i=0;i<TASK_COUNT;++i) {
    Tuple *log = dict_find(iter, 11001+i);
    if (log && log->type == TUPLE_INT) save_log(i, (TaskLog){log->value->uint32,0,0});
  }
#endif
  layer_mark_dirty(screen);
}

static void tick(struct tm *time, TimeUnits units) { (void)time; (void)units; layer_mark_dirty(screen); }

int main(void) {
  for (int i=0;i<TASK_COUNT;++i) {
    if (persist_get_size(LOG_KEY+i)==sizeof(TaskLog)) persist_read_data(LOG_KEY+i,&logs[i],sizeof(TaskLog));
    if (persist_exists(TITLE_KEY+i)) persist_read_string(TITLE_KEY+i,names[i],sizeof(names[i]));
  }
  window=window_create();
  Layer *root=window_get_root_layer(window);
  screen=layer_create(layer_get_bounds(root));
  layer_set_update_proc(screen,draw);
  layer_add_child(root,screen);
  window_set_click_config_provider(window,buttons);
  window_stack_push(window,true);
  tick_timer_service_subscribe(MINUTE_UNIT,tick);
  app_message_register_inbox_received(settings);
  app_message_open(256,64);
  app_event_loop();
  tick_timer_service_unsubscribe();
  app_message_deregister_callbacks();
  layer_destroy(screen);
  window_destroy(window);
}
