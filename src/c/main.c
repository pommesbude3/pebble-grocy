#include <pebble.h>

#define MAX_ITEMS 40
#define MAX_NAME 32

enum { ACT_REFRESH = 1, ACT_TOGGLE = 2 };

static Window *s_win;
static MenuLayer *s_menu;
static TextLayer *s_status;
static char s_names[MAX_ITEMS][MAX_NAME];
static bool s_done[MAX_ITEMS];
static int s_count;
static char s_status_buf[64] = "Lade ...";

static void show_status(const char *txt) {
  strncpy(s_status_buf, txt, sizeof(s_status_buf) - 1);
  text_layer_set_text(s_status, s_status_buf);
  layer_set_hidden(text_layer_get_layer(s_status), false);
  layer_set_hidden(menu_layer_get_layer(s_menu), true);
}

static void send_action(int action, int index) {
  DictionaryIterator *it;
  if (app_message_outbox_begin(&it) != APP_MSG_OK) return;
  dict_write_int32(it, MESSAGE_KEY_ACTION, action);
  dict_write_int32(it, MESSAGE_KEY_INDEX, index);
  app_message_outbox_send();
}

/* NAMES: Namen getrennt durch '\n'; DONE: String aus '0'/'1' */
static void parse_list(const char *names, const char *done) {
  s_count = 0;
  const char *p = names;
  while (*p && s_count < MAX_ITEMS) {
    const char *e = strchr(p, '\n');
    int len = e ? (int)(e - p) : (int)strlen(p);
    int n = len < MAX_NAME - 1 ? len : MAX_NAME - 1;
    memcpy(s_names[s_count], p, n);
    s_names[s_count][n] = '\0';
    s_done[s_count] = done && (int)strlen(done) > s_count && done[s_count] == '1';
    s_count++;
    if (!e) break;
    p = e + 1;
  }
}

static void inbox(DictionaryIterator *it, void *ctx) {
  Tuple *st = dict_find(it, MESSAGE_KEY_STATUS);
  Tuple *nm = dict_find(it, MESSAGE_KEY_NAMES);
  Tuple *dn = dict_find(it, MESSAGE_KEY_DONE);
  if (nm) {
    parse_list(nm->value->cstring, dn ? dn->value->cstring : NULL);
    if (s_count == 0) { show_status("Einkaufsliste ist leer"); return; }
    layer_set_hidden(text_layer_get_layer(s_status), true);
    layer_set_hidden(menu_layer_get_layer(s_menu), false);
    menu_layer_reload_data(s_menu);
  } else if (st) {
    show_status(st->value->cstring);
  }
}

static void out_failed(DictionaryIterator *it, AppMessageResult r, void *ctx) {
  show_status("Senden fehlgeschlagen");
}

static uint16_t num_rows(MenuLayer *m, uint16_t s, void *c) { return s_count; }

static void draw_row(GContext *ctx, const Layer *cell, MenuIndex *idx, void *c) {
  int i = idx->row;
  menu_cell_basic_draw(ctx, cell, s_names[i], s_done[i] ? "[x] erledigt" : "[ ] offen", NULL);
}

static void select_click(MenuLayer *m, MenuIndex *idx, void *c) {
  int i = idx->row;
  s_done[i] = !s_done[i];
  menu_layer_reload_data(s_menu);
  send_action(ACT_TOGGLE, i);
  vibes_short_pulse();
}

static void select_long(MenuLayer *m, MenuIndex *idx, void *c) {
  send_action(ACT_REFRESH, 0);
}

static void win_load(Window *w) {
  Layer *root = window_get_root_layer(w);
  GRect b = layer_get_bounds(root);
  s_menu = menu_layer_create(b);
  menu_layer_set_callbacks(s_menu, NULL, (MenuLayerCallbacks){
    .get_num_rows = num_rows,
    .draw_row = draw_row,
    .select_click = select_click,
    .select_long_click = select_long,
  });
#ifdef PBL_COLOR
  menu_layer_set_highlight_colors(s_menu, GColorIslamicGreen, GColorWhite);
#endif
  menu_layer_set_click_config_onto_window(s_menu, w);
  layer_add_child(root, menu_layer_get_layer(s_menu));

  s_status = text_layer_create(GRect(8, b.size.h / 2 - 40, b.size.w - 16, 80));
  text_layer_set_text_alignment(s_status, GTextAlignmentCenter);
  text_layer_set_font(s_status, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
  layer_add_child(root, text_layer_get_layer(s_status));
  show_status("Lade ...");
}

static void win_unload(Window *w) {
  menu_layer_destroy(s_menu);
  text_layer_destroy(s_status);
}

int main(void) {
  s_win = window_create();
  window_set_window_handlers(s_win, (WindowHandlers){ .load = win_load, .unload = win_unload });
  app_message_register_inbox_received(inbox);
  app_message_register_outbox_failed(out_failed);
  app_message_open(2048, 64);
  window_stack_push(s_win, true);
  app_event_loop();
  window_destroy(s_win);
  return 0;
}
