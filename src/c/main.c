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

/* parse_json_lines removed — message keys are sent individually now. */

static void inbox_received_callback(DictionaryIterator *iter, void *context)
{
  APP_LOG(APP_LOG_LEVEL_INFO, "Inbox received");

    /* Log every tuple in the incoming dictionary (INFO level so it appears
     * in standard logs). This helps diagnose why earlier runs only showed
     * the initial "Inbox received" line.
     */
    Tuple *t_iter = dict_read_first(iter);
    for (; t_iter; t_iter = dict_read_next(iter)) {
      if (t_iter->type == TUPLE_CSTRING && t_iter->value && t_iter->value->cstring) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Incoming tuple key=%lu type=STRING value=%s", (unsigned long)t_iter->key, t_iter->value->cstring);
      } else {
        APP_LOG(APP_LOG_LEVEL_INFO, "Incoming tuple key=%lu type=%d int=%ld", (unsigned long)t_iter->key, (int)t_iter->type, (long)t_iter->value->int32);
      }
    }

    for (int i = 0; i < MAX_LINES; i++) line_texts[i][0] = '\0';

    Tuple *t_prct = dict_find(iter, MESSAGE_KEY_prct);
    if (t_prct) {
      if (t_prct->type == TUPLE_CSTRING && t_prct->value->cstring) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Found prct (cstring): %s", t_prct->value->cstring);
        snprintf(line_texts[0], LINE_BUF, "Percent: %s", t_prct->value->cstring);
      } else {
        APP_LOG(APP_LOG_LEVEL_INFO, "Found prct (int): %ld", (long)t_prct->value->int32);
        snprintf(line_texts[0], LINE_BUF, "Percent: %ld", (long)t_prct->value->int32);
      }
    } else {
      APP_LOG(APP_LOG_LEVEL_DEBUG, "prct key not present in message");
    }

    Tuple *t_mig = dict_find(iter, MESSAGE_KEY_migration);
    if (t_mig && t_mig->value->cstring) {
      APP_LOG(APP_LOG_LEVEL_INFO, "Found migration: %s", t_mig->value->cstring);
      snprintf(line_texts[1], LINE_BUF, "Migration: %s", t_mig->value->cstring);
    } else {
      APP_LOG(APP_LOG_LEVEL_DEBUG, "migration key not present");
    }

    Tuple *t_users = dict_find(iter, MESSAGE_KEY_users);
    if (t_users && t_users->value->cstring) {
      APP_LOG(APP_LOG_LEVEL_INFO, "Found users: %s", t_users->value->cstring);
      snprintf(line_texts[2], LINE_BUF, "Users: %s", t_users->value->cstring);
    } else {
      APP_LOG(APP_LOG_LEVEL_DEBUG, "users key not present");
    }

    Tuple *t_files = dict_find(iter, MESSAGE_KEY_files);
    if (t_files && t_files->value->cstring) {
      APP_LOG(APP_LOG_LEVEL_INFO, "Found files: %s", t_files->value->cstring);
      snprintf(line_texts[3], LINE_BUF, "Files: %s", t_files->value->cstring);
    } else {
      APP_LOG(APP_LOG_LEVEL_DEBUG, "files key not present");
    }

    Tuple *t_dms = dict_find(iter, MESSAGE_KEY_dms);
    if (t_dms && t_dms->value->cstring) {
      APP_LOG(APP_LOG_LEVEL_INFO, "Found dms: %s", t_dms->value->cstring);
      snprintf(line_texts[4], LINE_BUF, "DMs: %s", t_dms->value->cstring);
    } else {
      APP_LOG(APP_LOG_LEVEL_DEBUG, "dms key not present");
    }

    /* Legacy: if there's a `text` tuple but no individual keys, show the raw JSON in the last line */
    Tuple *text_tuple = dict_find(iter, MESSAGE_KEY_text);
    if (text_tuple && text_tuple->value && text_tuple->value->cstring && line_texts[0][0] == '\0') {
      APP_LOG(APP_LOG_LEVEL_INFO, "Using legacy text tuple: %s", text_tuple->value->cstring);
      snprintf(line_texts[5], LINE_BUF, "%s", text_tuple->value->cstring);
    }

    /* Update text layers; leave any unused lines blank */
    for (int i = 0; i < MAX_LINES; i++) {
      if (text_layers[i]) text_layer_set_text(text_layers[i], line_texts[i]);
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
    /* If we have buffered text from an earlier incoming message, show it; otherwise show Loading on first line */
    if (line_texts[i][0] != '\0') text_layer_set_text(text_layers[i], line_texts[i]);
    else if (i == 0) text_layer_set_text(text_layers[i], "Loading");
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