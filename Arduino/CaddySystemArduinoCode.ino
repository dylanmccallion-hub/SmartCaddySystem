#include <lvgl.h>

#include <TFT_eSPI.h>

#include <XPT2046_Touchscreen.h>

#include <WiFi.h>
#include <PubSubClient.h>
#include <HX711.h>

// Update these with values suitable for your network.

const char* ssid = "mqtt-network";
const char* password = "1234567890";
const char* mqtt_server = "192.168.1.97";

const char* coffee_topic = "coffeeTopic";
const char* sugar_topic = "sugarTopic";
const char* inTopic = "arduino/tare";

WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastMsg = 0;
#define MSG_BUFFER_SIZE	(50)
char msg[MSG_BUFFER_SIZE];
int value = 0;
float weightCof = 0;

// Touchscreen pins
#define XPT2046_IRQ 36   // T_IRQ
#define XPT2046_MOSI 32  // T_DIN
#define XPT2046_MISO 39  // T_OUT
#define XPT2046_CLK 25   // T_CLK
#define XPT2046_CS 33    // T_CS

const int LOADCELL_DOUT_PIN_COF = 22;
const int LOADCELL_SCK_PIN_COF = 27;

// const int LOADCELL_DOUT_PIN_SUG = 1;
// const int LOADCELL_SCK_PIN_SUG = 3;

HX711 loadCellCof;
//HX711 loadCellSug;

SPIClass touchscreenSPI = SPIClass(VSPI);
XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);

#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320

// Touchscreen coordinates: (x, y) and pressure (z)
int x, y, z;

#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

// If logging is enabled, it will inform the user about what is happening in the library
void log_print(lv_log_level_t level, const char * buf) {
  LV_UNUSED(level);
  Serial.println(buf);
  Serial.flush();
}

// Get the Touchscreen data
void touchscreen_read(lv_indev_t * indev, lv_indev_data_t * data) {
  // Checks if Touchscreen was touched, and prints X, Y and Pressure (Z)
  if(touchscreen.tirqTouched() && touchscreen.touched()) {
    // Get Touchscreen points
    TS_Point p = touchscreen.getPoint();
    // Calibrate Touchscreen points with map function to the correct width and height
    x = map(p.x, 200, 3700, 1, SCREEN_WIDTH);
    y = map(p.y, 240, 3800, 1, SCREEN_HEIGHT);
    z = p.z;

    data->state = LV_INDEV_STATE_PRESSED;

    // Set the coordinates
    data->point.x = x;
    data->point.y = y;

    // Print Touchscreen info about X, Y and Pressure (Z) on the Serial Monitor
    /* Serial.print("X = ");
    Serial.print(x);
    Serial.print(" | Y = ");
    Serial.print(y);
    Serial.print(" | Pressure = ");
    Serial.print(z);
    Serial.println();*/
  }
  else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

static lv_obj_t * value_1;
static lv_obj_t * value_2;
static lv_obj_t * top_label;

// Callback for Button 1 (btn1)
static void event_handler_btn1(lv_event_t * e) {
  lv_event_code_t code = lv_event_get_code(e);
  lv_obj_t * btn = (lv_obj_t *) lv_event_get_target(e);  // Get the button object
  lv_obj_t * label = lv_obj_get_child(btn, 0);           // Get the label inside the button

  if (code == LV_EVENT_CLICKED) {

    lv_obj_t * slider = (lv_obj_t*) lv_event_get_user_data(e);  
    lv_slider_set_value(slider, 0, LV_ANIM_OFF);  // Set slider value to 0 without animation

    lv_label_set_text(value_1, "0%");

    LV_LOG_USER("Button 1 clicked");
  }
}

// Callback for Button 2 (btn2)
static void event_handler_btn2(lv_event_t * e) {
  lv_event_code_t code = lv_event_get_code(e);
  lv_obj_t * btn = (lv_obj_t *) lv_event_get_target(e);  // Get the button object
  lv_obj_t * label = lv_obj_get_child(btn, 0);           // Get the label inside the button

  if (code == LV_EVENT_CLICKED) {

    lv_obj_t * slider = (lv_obj_t*) lv_event_get_user_data(e);  
    lv_slider_set_value(slider, 0, LV_ANIM_OFF);  // Set slider value to 0 without animation

    lv_label_set_text(value_2, "0%");

    LV_LOG_USER("Button 2 clicked");
  }
}

// Callback for Slider 1
static void slider1_event_callback(lv_event_t * e) {
  lv_obj_t * slider = (lv_obj_t*) lv_event_get_target(e);
  char buf[8];
  lv_snprintf(buf, sizeof(buf), "%d%%", (int)lv_slider_get_value(slider));
  //lv_label_set_text(value_1, buf);
  lv_label_set_text(value_2, buf);
  LV_LOG_USER("Slider 1 changed to %d%%", (int)lv_slider_get_value(slider));
}

// Create the main GUI with 2 buttons and 2 sliders
void lv_create_main_gui(void) {
  // Set background color to black
  lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), LV_PART_MAIN);
  
  // Create a style for green buttons and sliders with white text
  static lv_style_t green_style;
  lv_style_init(&green_style);
  lv_style_set_bg_color(&green_style, lv_color_hex(0x00ce17));  // Green background
  lv_style_set_border_color(&green_style, lv_color_hex(0x00ce17));  // Green border
  lv_style_set_text_color(&green_style, lv_color_white());  // White text

  // Create a style for the slider indicator (progress bar)
  static lv_style_t slider_indicator_style;
  lv_style_init(&slider_indicator_style);
  lv_style_set_bg_color(&slider_indicator_style, lv_color_hex(0x00ce17));  // Green for slider's indicator
  
  // Create a style for the slider knob
  static lv_style_t slider_knob_style;
  lv_style_init(&slider_knob_style);
  lv_style_set_bg_color(&slider_knob_style, lv_color_hex(0x00ce17));  // Green for slider's knob

  // Create Button 1
  lv_obj_t * btn1 = lv_button_create(lv_screen_active());
  lv_obj_add_event_cb(btn1, event_handler_btn1, LV_EVENT_ALL, NULL);
  lv_obj_add_style(btn1, &green_style, LV_PART_MAIN);  // Apply green style with white text
  lv_obj_align(btn1, LV_ALIGN_CENTER, -100, -20);  // Position Button 1
  lv_obj_t * btn1_label = lv_label_create(btn1);
  lv_label_set_text(btn1_label, "Tare");
  lv_obj_center(btn1_label);

  // Create Button 2
  lv_obj_t * btn2 = lv_button_create(lv_screen_active());
  lv_obj_add_event_cb(btn2, event_handler_btn2, LV_EVENT_ALL, NULL);
  lv_obj_add_style(btn2, &green_style, LV_PART_MAIN);  // Apply green style with white text
  lv_obj_align(btn2, LV_ALIGN_CENTER, 100, -20);   // Position Button 2
  lv_obj_t * btn2_label = lv_label_create(btn2);
  lv_label_set_text(btn2_label, "Tare");
  lv_obj_center(btn2_label);

  // Create Slider 1
  lv_obj_t * slider1 = lv_slider_create(lv_screen_active());
  lv_obj_align(slider1, LV_ALIGN_CENTER, 0, 80);  // Position Slider 1
  lv_obj_add_event_cb(slider1, slider1_event_callback, LV_EVENT_VALUE_CHANGED, NULL);
  lv_slider_set_range(slider1, 0, 100);

  // Apply green styles to the slider (background, indicator, and knob)
  lv_obj_add_style(slider1, &green_style, LV_PART_MAIN);  // Green background
  lv_obj_add_style(slider1, &slider_indicator_style, LV_PART_INDICATOR);  // Green indicator
  lv_obj_add_style(slider1, &slider_knob_style, LV_PART_KNOB);  // Green knob

  // Create a label at the center top of the screen
  static lv_style_t label_style;
  lv_style_init(&label_style);
  lv_style_set_text_color(&label_style, lv_color_white()); // Set label text to green
  lv_style_set_text_font(&label_style, &lv_font_montserrat_32); // Set font to size (32px)

  // Create labels above the Slider for displaying the value
  value_1 = lv_label_create(lv_scr_act());
  lv_label_set_text(value_1, "0%");
  lv_obj_add_style(value_1, &label_style, 0);  // Apply large label style
  lv_obj_set_style_text_color(value_1, lv_color_white(), LV_PART_MAIN);  // Set label text to white
  lv_obj_align_to(value_1, slider1, LV_ALIGN_OUT_TOP_LEFT, 20, -20);  // Position label above Slider (left-aligned)
  //lv_obj_set_style_transform_zoom(value_1, 384, 0);

  value_2 = lv_label_create(lv_scr_act());
  lv_label_set_text(value_2, "0%");
  lv_obj_add_style(value_2, &label_style, 0);  // Apply large label style
  lv_obj_set_style_text_color(value_2, lv_color_white(), LV_PART_MAIN);  // Set label text to white
  lv_obj_align_to(value_2, slider1, LV_ALIGN_OUT_TOP_RIGHT, -20, -20);  // Position label above Slider (right-aligned)
  //lv_obj_set_style_transform_zoom(value_2, 384, 0);

  // Create a label at the center top of the screen
  static lv_style_t top_label_style;
  lv_style_init(&top_label_style);
  lv_style_set_text_color(&top_label_style, lv_color_hex(0x00ce17)); // Set label text to green

  top_label = lv_label_create(lv_scr_act()); // Create the label
  lv_label_set_text(top_label, "Not Connected"); // Set the label text
  lv_obj_add_style(top_label, &top_label_style, 0); // Apply the style to the label
  lv_obj_align(top_label, LV_ALIGN_TOP_MID, 0, 10); // Align it to the center top with some padding

  lv_obj_t * info_label_1 = lv_label_create(lv_scr_act()); // Create the label
  lv_label_set_text(info_label_1, "Coffee"); // Set the label text
  lv_obj_add_style(info_label_1, &label_style, 0); // Apply the style to the label
  lv_obj_align(info_label_1, LV_ALIGN_TOP_MID, -100, 40); // Align it to the center top with some padding
  //lv_obj_set_style_transform_zoom(info_label_1, 384, 0);

  lv_obj_t * info_label_2 = lv_label_create(lv_scr_act()); // Create the label
  lv_label_set_text(info_label_2, "Sugar"); // Set the label text
  lv_obj_add_style(info_label_2, &label_style, 0); // Apply the style to the label
  lv_obj_align(info_label_2, LV_ALIGN_TOP_MID, 100, 40); // Align it to the center top with some padding
  //lv_obj_set_style_transform_zoom(info_label_2, 384, 0);
}

void setup_wifi() {
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
}

void handle_wifi() {
  // Check WiFi connection status in a non-blocking way
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
  } else {
    Serial.println("WiFi connected");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());

    // Update the top_label text to "Connected + IP"
    String label_text = "Connected: " + WiFi.localIP().toString();
    lv_label_set_text(top_label, label_text.c_str()); // Set new label text
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  lv_label_set_text(value_1, "0%");

  lv_label_set_text(value_2, "0%");

  loadCellCof.tare();
  
  
  Serial.print(inTopic);
  Serial.print("] ");
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();

}

void reconnect() {
  static unsigned long lastReconnectAttempt = 0;
  if (!client.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > 5000) { // Try to reconnect every 5 seconds
      lastReconnectAttempt = now;
      Serial.print("Attempting MQTT connection...");
      String clientId = "ESP8266Client-";
      clientId += String(random(0xffff), HEX);
      if (client.connect(clientId.c_str())) {
        Serial.println("connected");
        client.publish("outTopic", "Connected");
        client.subscribe(inTopic);
      } else {
        Serial.print("failed, rc=");
        Serial.print(client.state());
        Serial.println(" try again in 5 seconds");
      }
    }
  }
}

void setup() {

  String LVGL_Arduino = String("LVGL Library Version: ") + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();
  Serial.begin(115200);
  Serial.println(LVGL_Arduino);

  loadCellCof.begin(LOADCELL_DOUT_PIN_COF, LOADCELL_SCK_PIN_COF);
  loadCellCof.set_scale();
  loadCellCof.tare();
  Serial.println("Load cell coffee initialized.");

  // loadCellSug.begin(LOADCELL_DOUT_PIN_SUG, LOADCELL_SCK_PIN_SUG);
  // loadCellSug.set_scale();
  // loadCellSug.tare();
  // Serial.println("Load cell sugar initialized.");
  
  // Start LVGL
  lv_init();
  // Register print function for debugging
  lv_log_register_print_cb(log_print);

  // Start the SPI for the touchscreen and init the touchscreen
  touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touchscreen.begin(touchscreenSPI);
  // Set the Touchscreen rotation in landscape mode
  // Note: in some displays, the touchscreen might be upside down, so you might need to set the rotation to 0: touchscreen.setRotation(0);
  touchscreen.setRotation(2);

  // Create a display object
  lv_display_t * disp;
  // Initialize the TFT display using the TFT_eSPI library
  disp = lv_tft_espi_create(SCREEN_WIDTH, SCREEN_HEIGHT, draw_buf, sizeof(draw_buf));
  lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_270);
    
  // Initialize an LVGL input device object (Touchscreen)
  lv_indev_t * indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  // Set the callback function to read Touchscreen input
  lv_indev_set_read_cb(indev, touchscreen_read);

  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);

  // Function to draw the GUI (text, buttons and sliders)
  lv_create_main_gui();
}

void loop() {
  lv_task_handler();  // let the GUI do its work
  lv_tick_inc(5);     // tell LVGL how much time has passed
  delay(5);           // let this time pass

  // Handle non-blocking WiFi connection
  handle_wifi();

  //float weightSug = 0;

  weightCof = loadCellCof.get_units(5);
  float sensitivity_factor = 0.001f;

  weightCof = max(0.0f, min(100.0f, weightCof * sensitivity_factor));
  
  Serial.print("Weight: ");
  Serial.println(weightCof);

  // weightSug = loadCellSug.get_units(5);
  // Serial.print("Weight: ");
  // Serial.println(weightSug);

  // if (loadCell.is_ready()) {
  //   weight = loadCell.get_units(5);
  //   Serial.print("Weight: ");
  //   Serial.println(weight);
  // } else {
  //   Serial.println("HX711 not ready.");
  // }

  char coffee_str[8];
  snprintf(coffee_str, sizeof(coffee_str), "%.0f%%", weightCof); // Format as percentage
  lv_label_set_text(value_1, coffee_str);

  // char sugar_str[8];
  // snprintf(sugar_str, sizeof(sugar_str), "%.0f%%", weightSug); // Format as percentage
  // lv_label_set_text(value_2, sugar_str);

  if (WiFi.status() == WL_CONNECTED) {
    reconnect();  // Non-blocking MQTT connection
    client.loop();  // Ensure MQTT is handled

    unsigned long now = millis();
    if (now - lastMsg > 2000) {  // Publish every 2 seconds
      lastMsg = now;

      // Get the current text from value_1 and value_2 labels
      //const char* coffee_level = lv_label_get_text(value_1);
      const char* sugar_level = lv_label_get_text(value_2);
      

      Serial.print("Publishing coffee level: ");
      // Serial.println(coffee_level);
      // client.publish(coffee_topic, coffee_level);
      Serial.println(coffee_str);
      client.publish(coffee_topic, coffee_str);

      Serial.print("Publishing sugar level: ");
      Serial.println(sugar_level);
      client.publish(sugar_topic, sugar_level);

    }
  }
}
