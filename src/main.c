#include <pebble.h>
#include <string.h>

// Begrenzt, damit die ITEMS-Nachricht in den AppMessage-Puffer passt.
// Aplite (erste Pebble-Generation) hat einen deutlich kleineren Puffer.
#ifdef PBL_PLATFORM_APLITE
#define MAX_ITEMS 4
#define ITEM_LEN 20
#define INBOX_SIZE 256
#else
// 32 Zeilen x 32 Zeichen + DONE-Flags = ca. 1,1 KB < 4096 Bytes
#define MAX_ITEMS 32
#define ITEM_LEN 32
#define INBOX_SIZE 4096
#endif

#define KEY_ACTION 0
#define KEY_INDEX 1
#define KEY_ITEMS 2
#define KEY_DONE 3
#define KEY_STATUS 4

static Window *s_window;
static MenuLayer *s_menu_layer;
static char s_items[MAX_ITEMS][ITEM_LEN];
static bool s_done[MAX_ITEMS];
static int s_item_count = 0;
static char s_status[64] = "Lade ...";

static void mark_dirty(void) {
  if (s_menu_layer) layer_mark_dirty(menu_layer_get_layer(s_menu_layer));
}

static void set_status(const char *msg) {
  snprintf(s_status, sizeof(s_status), "%s", msg);
  mark_dirty();
}

static void send_action(const char *action, int index) {
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) return;
  dict_write_cstring(iter, KEY_ACTION, action);
  if (index >= 0) dict_write_int8(iter, KEY_INDEX, (int8_t)index);
  app_message_outbox_send();
}

static void request_refresh(void) {
  send_action("REFRESH", -1);
}

static uint16_t get_num_rows(MenuLayer *menu_layer, uint16_t section_index, void *context) {
  return s_item_count > 0 ? (uint16_t)s_item_count : 1;
}

static int16_t get_header_height(MenuLayer *menu_layer, uint16_t section_index, void *context) {
  return 0;
}

static void draw_row(GContext *ctx, const Layer *cell_layer, MenuIndex *cell_index, void *context) {
  if (s_item_count == 0) {
    menu_cell_basic_draw(ctx, cell_layer, "Keine Artikel", s_status, NULL);
  } else if (cell_index->row < s_item_count) {
    char sub[24];
    snprintf(sub, sizeof(sub), "%s", s_done[cell_index->row] ? "erledigt" : "offen");
    menu_cell_basic_draw(ctx, cell_layer, s_items[cell_index->row], sub, NULL);
  }
}

static void select_click(MenuLayer *menu_layer, MenuIndex *cell_index, void *context) {
  if (s_item_count > 0 && cell_index->row < s_item_count) {
    send_action("TOGGLE", (int)cell_index->row);
  }
}

static void parse_items(const char *items, const char *done) {
  s_item_count = 0;
  const char *p = items;
  while (p && *p && s_item_count < MAX_ITEMS) {
    const char *nl = strchr(p, '\n');
    size_t len = nl ? (size_t)(nl - p) : strlen(p);
    if (len >= ITEM_LEN) len = ITEM_LEN - 1;
    memcpy(s_items[s_item_count], p, len);
    s_items[s_item_count][len] = '\0';
    s_item_count++;
    if (!nl) break;
    p = nl + 1;
  }
  int i = 0;
  const char *d = done;
  while (d && *d && i < MAX_ITEMS) {
    s_done[i] = (*d == '1');
    i++;
    d = strchr(d, ',');
    if (d) d++;
  }
  while (i < MAX_ITEMS) { s_done[i] = false; i++; }
  if (s_item_count == 0) set_status("Liste leer");
  mark_dirty();
}

static void in_received(DictionaryIterator *iter, void *context) {
  Tuple *items = dict_find(iter, KEY_ITEMS);
  Tuple *done = dict_find(iter, KEY_DONE);
  Tuple *status = dict_find(iter, KEY_STATUS);
  if (items) {
    parse_items(items->value->cstring, done ? done->value->cstring : "");
  } else if (status) {
    set_status(status->value->cstring);
  }
}

static void in_dropped(AppMessageResult reason, void *context) {
  // z. B. wenn die Nachricht trotz Begrenzung nicht in den Puffer passt
  set_status("Nachricht zu gross");
}

static void out_sent(DictionaryIterator *iter, void *context) {}
static void out_failed(DictionaryIterator *iter, AppMessageResult reason, void *context) {
  set_status("Senden fehlgeschlagen");
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  s_menu_layer = menu_layer_create(bounds);
  menu_layer_set_callbacks(s_menu_layer, NULL, (MenuLayerCallbacks) {
    .get_num_rows = get_num_rows,
    .get_header_height = get_header_height,
    .draw_row = draw_row,
    .select_click = select_click,
  });
  menu_layer_set_click_config_onto_window(s_menu_layer, window);
  layer_add_child(root, menu_layer_get_layer(s_menu_layer));
}

static void window_unload(Window *window) {
  menu_layer_destroy(s_menu_layer);
}

int main(void) {
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  app_message_register_inbox_received(in_received);
  app_message_register_inbox_dropped(in_dropped);
  app_message_register_outbox_sent(out_sent);
  app_message_register_outbox_failed(out_failed);
  // Inbox-Puffer gross genug fuer die komplette Liste (ausser Aplite, s. o.)
  app_message_open(INBOX_SIZE, 512);

  request_refresh();
  app_event_loop();
  window_destroy(s_window);
  return 0;
}
