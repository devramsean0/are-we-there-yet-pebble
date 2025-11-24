#include <pebble.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

static Window *window;
#define MAX_LINES 6
#define LINE_BUF 128

static TextLayer *text_layers[MAX_LINES];
/* Persistent buffers for text shown in each layer. Must remain valid
 * after the inbox handler returns because TextLayer stores only a pointer
 * to the provided string.
 */
static char line_texts[MAX_LINES][LINE_BUF];

const uint32_t inbox_size = 64;
const uint32_t outbox_size = 256;

/* Parse top-level JSON key/value pairs into out_lines. Returns number of lines parsed.
 * out_lines should be an array of `max_lines` strings each of size LINE_BUF.
 */
static int parse_json_lines(const char *json, char out_lines[][LINE_BUF], int max_lines) {
  if (!json || !out_lines || max_lines <= 0) return 0;
  const char *p = json;
  int line_count = 0;

  while (p && *p && line_count < max_lines) {
    /* Find next quoted key */
    const char *q1 = strchr(p, '"');
    if (!q1) break;
    const char *kstart = q1 + 1;
    const char *kend = strchr(kstart, '"');
    if (!kend) break;
    size_t klen = kend - kstart;
    char key[64] = {0};
    if (klen >= sizeof(key)) klen = sizeof(key)-1;
    strncpy(key, kstart, klen);

    /* Move after key */
    p = kend + 1;
    /* Find colon */
    p = strchr(p, ':');
    if (!p) break;
    p++; /* after colon */
    while (*p && isspace((unsigned char)*p)) p++;

    char val[LINE_BUF] = {0};
    if (*p == '"') {
      /* string value */
      const char *vstart = p + 1;
      const char *vend = strchr(vstart, '"');
      if (!vend) break;
      size_t vlen = vend - vstart;
      if (vlen >= sizeof(val)) vlen = sizeof(val)-1;
      strncpy(val, vstart, vlen);
      p = vend + 1;
    } else {
      /* number, true, false, null or unquoted value */
      const char *vstart = p;
      const char *vend = vstart;
      while (*vend && *vend != ',' && *vend != '}' && !isspace((unsigned char)*vend)) vend++;
      size_t vlen = vend - vstart;
      if (vlen >= sizeof(val)) vlen = sizeof(val)-1;
      strncpy(val, vstart, vlen);
      /* trim trailing spaces */
      size_t tv = strlen(val);
      while (tv > 0 && isspace((unsigned char)val[tv-1])) { val[tv-1] = '\0'; tv--; }
      p = vend;
    }

    /* Write into out_lines[line_count] as "key: value" */
    snprintf(out_lines[line_count], LINE_BUF, "%s: %s", key, val);
    line_count++;
  }

  return line_count;
}

static void inbox_received_callback(DictionaryIterator *iter, void *context)
{
  APP_LOG(APP_LOG_LEVEL_INFO, "Inbox received");

    Tuple *text_tuple = dict_find(iter, MESSAGE_KEY_text);
    if (text_tuple)
    {
        if (!text_layers[0]) {
          APP_LOG(APP_LOG_LEVEL_WARNING, "Text layers not ready yet; ignoring message");
          return;
        }
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Text: %s", text_tuple->value->cstring);

        const char *json = text_tuple->value->cstring;
        for (int i = 0; i < MAX_LINES; i++) line_texts[i][0] = '\0';
        int n = parse_json_lines(json, line_texts, MAX_LINES);

        if (n > 0) {
          for (int i = 0; i < MAX_LINES; i++) {
            if (i < n) {
              text_layer_set_text(text_layers[i], line_texts[i]);
            } else {
              /* Clear remaining lines */
              text_layer_set_text(text_layers[i], "");
            }
          }
        } else {
          /* No parsed pairs; display raw JSON in first line and clear others */
          snprintf(line_texts[0], LINE_BUF, "%s", json);
          text_layer_set_text(text_layers[0], line_texts[0]);
          for (int i = 1; i < MAX_LINES; i++) text_layer_set_text(text_layers[i], "");
        }
    }
}

static void window_load(Window *window)
{
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  /* Create multiple text layers stacked vertically */
  int line_height = 20;
  int total_height = MAX_LINES * line_height;
  int start_y = (bounds.size.h - total_height) / 2;
  for (int i = 0; i < MAX_LINES; i++) {
    text_layers[i] = text_layer_create(GRect(0, start_y + i * line_height, bounds.size.w, line_height));
    text_layer_set_text_alignment(text_layers[i], GTextAlignmentCenter);
    if (i == 0) text_layer_set_text(text_layers[i], "Loading");
    else text_layer_set_text(text_layers[i], "");
    layer_add_child(window_layer, text_layer_get_layer(text_layers[i]));
  }
}

static void window_unload(Window *window)
{
  for (int i = 0; i < MAX_LINES; i++) {
    if (text_layers[i]) {
      text_layer_destroy(text_layers[i]);
      text_layers[i] = NULL;
    }
  }
}

int main(void)
{
  window = window_create();
  window_set_window_handlers(window, (WindowHandlers){
                                         .load = window_load,
                                         .unload = window_unload,
                                     });
  window_stack_push(window, true);

  app_message_register_inbox_received(inbox_received_callback);
  app_message_open(inbox_size, outbox_size);

  app_event_loop();
}