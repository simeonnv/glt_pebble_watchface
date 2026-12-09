#include <pebble.h>

static Window *s_window;
static GBitmap *s_background;
static BitmapLayer *s_background_layer;
static TextLayer *s_time_layer;
static TextLayer *s_date_layer;
static TextLayer *s_bpm_layer;
static TextLayer *s_heading_layer;
static TextLayer *s_battery_layer;
static GFont s_time_font;
static GFont s_small_font;

static const char *const s_directions[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
static const char *const s_weekdays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

static void update_time(void) {
  time_t now = time(NULL);
  struct tm *tick_time = localtime(&now);
  static char s_buffer[8];
  static char s_date_buffer[16];
  strftime(s_buffer, sizeof(s_buffer), clock_is_24h_style() ? "%H:%M" : "%I:%M", tick_time);
  text_layer_set_text(s_time_layer, s_buffer);
  snprintf(s_date_buffer, sizeof(s_date_buffer), "%s %02d.%02d", s_weekdays[tick_time->tm_wday % 7],
           tick_time->tm_mday % 100, (tick_time->tm_mon + 1) % 100);
  text_layer_set_text(s_date_layer, s_date_buffer);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  update_time();
}

static void battery_handler(BatteryChargeState state) {
  static char s_buffer[8];
  snprintf(s_buffer, sizeof(s_buffer), "%d%%", state.charge_percent % 1000);
  text_layer_set_text(s_battery_layer, s_buffer);
}

static void update_bpm(void) {
  static char s_buffer[16];
  int bpm = 0;
#if defined(PBL_HEALTH)
  bpm = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);
#endif
  if (bpm > 0) {
    snprintf(s_buffer, sizeof(s_buffer), "%d BPM", bpm);
  } else {
    snprintf(s_buffer, sizeof(s_buffer), "-- BPM");
  }
  text_layer_set_text(s_bpm_layer, s_buffer);
}

#if defined(PBL_HEALTH)
static void health_handler(HealthEventType event, void *context) {
  if (event == HealthEventHeartRateUpdate || event == HealthEventSignificantUpdate) {
    update_bpm();
  }
}
#endif

static void compass_handler(CompassHeadingData heading) {
  static char s_buffer[16];
  if (heading.compass_status == CompassStatusCalibrating || heading.compass_status == CompassStatusCalibrated) {
    int degrees = TRIGANGLE_TO_DEG(TRIG_MAX_ANGLE - heading.magnetic_heading) % 360;
    snprintf(s_buffer, sizeof(s_buffer), "%d\u00B0 %s", degrees, s_directions[((degrees * 2 + 45) / 90) % 8]);
  } else {
    snprintf(s_buffer, sizeof(s_buffer), "--\u00B0");
  }
  text_layer_set_text(s_heading_layer, s_buffer);
}

static TextLayer *create_side_layer(Layer *root, GRect frame, GTextAlignment alignment) {
  TextLayer *layer = text_layer_create(frame);
  text_layer_set_background_color(layer, GColorClear);
  text_layer_set_text_color(layer, GColorWhite);
  text_layer_set_font(layer, s_small_font);
  text_layer_set_text_alignment(layer, alignment);
  layer_add_child(root, text_layer_get_layer(layer));
  return layer;
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  s_background = gbitmap_create_with_resource(RESOURCE_ID_BACKGROUND);
  GSize image_size = gbitmap_get_bounds(s_background).size;
  int16_t image_top = bounds.size.h - image_size.h;
  s_background_layer = bitmap_layer_create(GRect(0, image_top, bounds.size.w, image_size.h));
  bitmap_layer_set_bitmap(s_background_layer, s_background);
  bitmap_layer_set_alignment(s_background_layer, GAlignBottom);
  layer_add_child(root, bitmap_layer_get_layer(s_background_layer));

  s_time_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_VGA_48));
  s_small_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_VGA_16));

  s_time_layer = text_layer_create(GRect(0, 7, bounds.size.w, 54));
  text_layer_set_background_color(s_time_layer, GColorClear);
  text_layer_set_text_color(s_time_layer, GColorWhite);
  text_layer_set_font(s_time_layer, s_time_font);
  text_layer_set_text_alignment(s_time_layer, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(s_time_layer));

  int16_t half = bounds.size.w / 2;
  s_date_layer = create_side_layer(root, GRect(0, 1, bounds.size.w, 24), GTextAlignmentCenter);
  s_bpm_layer = create_side_layer(root, GRect(10, 57, half - 10, 24), GTextAlignmentLeft);
  s_heading_layer = create_side_layer(root, GRect(half, 57, half - 10, 24), GTextAlignmentRight);
  text_layer_set_text(s_heading_layer, "--\u00B0");
  s_battery_layer = create_side_layer(root, GRect(0, 57, bounds.size.w, 24), GTextAlignmentCenter);
  battery_handler(battery_state_service_peek());

  update_time();
  update_bpm();
}

static void window_unload(Window *window) {
  text_layer_destroy(s_battery_layer);
  text_layer_destroy(s_heading_layer);
  text_layer_destroy(s_bpm_layer);
  text_layer_destroy(s_date_layer);
  text_layer_destroy(s_time_layer);
  fonts_unload_custom_font(s_small_font);
  fonts_unload_custom_font(s_time_font);
  bitmap_layer_destroy(s_background_layer);
  gbitmap_destroy(s_background);
}

static void init(void) {
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  compass_service_set_heading_filter(DEG_TO_TRIGANGLE(2));
  compass_service_subscribe(compass_handler);
  battery_state_service_subscribe(battery_handler);
#if defined(PBL_HEALTH)
  health_service_events_subscribe(health_handler, NULL);
#endif
}

static void deinit(void) {
#if defined(PBL_HEALTH)
  health_service_events_unsubscribe();
#endif
  battery_state_service_unsubscribe();
  compass_service_unsubscribe();
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
