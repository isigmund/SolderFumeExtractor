#include <Arduino.h>
#include <Encoder.h>

// ============================================================================
// PIN DEFINITIONS
// ============================================================================
#define ENCODER_CLK_PIN     21
#define ENCODER_DT_PIN      22
#define ENCODER_SW_PIN      23
#define MOMENTARY_SW_PIN    20
#define PWM_OUTPUT_PIN      17
#define DIGITAL_OUTPUT_PIN  18
#define LED_PIN             13           // Teensy LC onboard LED

// ============================================================================
// CONFIGURATION
// ============================================================================
#define PWM_STEP_PERCENT    5        // Duty cycle changes by 5% per encoder detent
#define ENCODER_DEBOUNCE_MS 50       // Debounce time for encoder button and switches
#define ENCODER_POLL_MS     10       // How often to check encoder position

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================
Encoder encoder(ENCODER_CLK_PIN, ENCODER_DT_PIN);

// PWM duty cycle state (0-100%)
int pwm_duty_cycle = 0;

// Output states
bool pwm_enabled = false;           // true = 50%, false = 0%
bool digital_output_state = false;  // true = ON, false = OFF

// Timing for debouncing
unsigned long last_encoder_sw_time = 0;
unsigned long last_momentary_sw_time = 0;
long last_encoder_position = 0;

// Heartbeat timing
unsigned long last_heartbeat_time = 0;

// ============================================================================
// FUNCTION DECLARATIONS
// ============================================================================
void setup_pins();
void setup_pwm();
void read_encoder_button();
void read_momentary_switch();
void update_pwm_output();
void update_digital_output();
void print_status();
void send_heartbeat();

// ============================================================================
// SETUP
// ============================================================================
void setup() {

  // setup pins as the first action to ensure that everything is off initially
  setup_pins();
  setup_pwm();

  Serial.begin(115200);
  delay(1000);  // Give serial monitor time to connect
  
  Serial.println("\n========================================");
  Serial.println("Teensy LC Solder Fume Extractor Control");
  Serial.println("========================================\n");
  
  Serial.println("Initialization complete!");
  Serial.println("Ready to accept commands.\n");
}

// ============================================================================
// MAIN LOOP
// ============================================================================
void loop() {
  // Read encoder rotation and update PWM
  static unsigned long last_poll = 0;
  if (millis() - last_poll >= ENCODER_POLL_MS) {
    long encoder_position = encoder.read();
    
    // Each encoder detent is typically 4 steps
    if (encoder_position != last_encoder_position) {
      int position_change = encoder_position - last_encoder_position;
      
      // Calculate number of detents (4 steps per detent)
      // Negate to reverse encoder direction
      int detent_change = -(position_change / 4);
      
      if (detent_change != 0) {
        // Only update if PWM is enabled (at 50%)
        if (pwm_enabled) {
          int new_duty = pwm_duty_cycle + (detent_change * PWM_STEP_PERCENT);
          
          // Constrain to 0-100% (but keep at 50% when enabled)
          if (new_duty < 0) new_duty = 0;
          if (new_duty > 100) new_duty = 100;
          
          pwm_duty_cycle = new_duty;
          update_pwm_output();
          print_status();
        }
        
        last_encoder_position = encoder_position;
      }
    }
    
    last_poll = millis();
  }
  
  // Read encoder button
  read_encoder_button();
  
  // Read momentary switch
  read_momentary_switch();
  
  // Send heartbeat every 5 seconds
  send_heartbeat();
}

// ============================================================================
// SETUP FUNCTIONS
// ============================================================================
void setup_pins() {
  // Configure pins
  pinMode(ENCODER_SW_PIN, INPUT_PULLUP);
  pinMode(MOMENTARY_SW_PIN, INPUT_PULLUP);
  pinMode(PWM_OUTPUT_PIN, OUTPUT);
  pinMode(DIGITAL_OUTPUT_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  
  // Initialize outputs to safe state
  digitalWrite(PWM_OUTPUT_PIN, LOW);
  digitalWrite(DIGITAL_OUTPUT_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  
  Serial.println("Pins configured:");
  Serial.printf("  Encoder CLK:        Pin %d\n", ENCODER_CLK_PIN);
  Serial.printf("  Encoder DT:         Pin %d\n", ENCODER_DT_PIN);
  Serial.printf("  Encoder Button:     Pin %d\n", ENCODER_SW_PIN);
  Serial.printf("  Momentary Switch:   Pin %d\n", MOMENTARY_SW_PIN);
  Serial.printf("  PWM Output:         Pin %d\n", PWM_OUTPUT_PIN);
  Serial.printf("  Digital Output:     Pin %d\n\n", DIGITAL_OUTPUT_PIN);
}

void setup_pwm() {
  // Configure PWM frequency for pin 17 (Teensy LC)
  // Using default PWM frequency which is suitable for fan control
  analogWriteFrequency(PWM_OUTPUT_PIN, 10000);  // 10 kHz PWM frequency
  
  Serial.println("PWM configured:");
  Serial.println("  Frequency:   10 kHz");
  Serial.println("  Initial:     0% (OFF)\n");
}

// ============================================================================
// INPUT HANDLING FUNCTIONS
// ============================================================================
void read_encoder_button() {
  // Check if button is pressed (LOW when pressed due to PULLUP)
  if (digitalRead(ENCODER_SW_PIN) == LOW) {
    unsigned long current_time = millis();
    
    // Debounce: only accept if enough time has passed
    if (current_time - last_encoder_sw_time > ENCODER_DEBOUNCE_MS) {
      // Toggle between 0% and 50%
      pwm_enabled = !pwm_enabled;
      
      if (pwm_enabled) {
        pwm_duty_cycle = 50;
        Serial.println("[Encoder Button] Pressed -> PWM enabled (50%)");
      } else {
        pwm_duty_cycle = 0;
        Serial.println("[Encoder Button] Pressed -> PWM disabled (0%)");
      }
      
      update_pwm_output();
      print_status();
      
      last_encoder_sw_time = current_time;
      
      // Wait for button release to avoid repeated triggers
      while (digitalRead(ENCODER_SW_PIN) == LOW) {
        delay(10);
      }
      delay(ENCODER_DEBOUNCE_MS);  // Debounce on release
    }
  }
}

void read_momentary_switch() {
  // Check if button is pressed (LOW when pressed due to PULLUP)
  if (digitalRead(MOMENTARY_SW_PIN) == LOW) {
    unsigned long current_time = millis();
    
    // Debounce: only accept if enough time has passed
    if (current_time - last_momentary_sw_time > ENCODER_DEBOUNCE_MS) {
      // Toggle digital output
      digital_output_state = !digital_output_state;
      
      if (digital_output_state) {
        Serial.println("[Momentary Switch] Pressed -> Digital output ON");
      } else {
        Serial.println("[Momentary Switch] Pressed -> Digital output OFF");
      }
      
      update_digital_output();
      print_status();
      
      last_momentary_sw_time = current_time;
      
      // Wait for button release to avoid repeated triggers
      while (digitalRead(MOMENTARY_SW_PIN) == LOW) {
        delay(10);
      }
      delay(ENCODER_DEBOUNCE_MS);  // Debounce on release
    }
  }
}

// ============================================================================
// OUTPUT CONTROL FUNCTIONS
// ============================================================================
void update_pwm_output() {
  // Convert duty cycle percentage to 8-bit PWM value (0-255)
  uint8_t pwm_value = (pwm_duty_cycle * 255) / 100;
  analogWrite(PWM_OUTPUT_PIN, pwm_value);
}

void update_digital_output() {
  digitalWrite(DIGITAL_OUTPUT_PIN, digital_output_state ? HIGH : LOW);
}

// ============================================================================
// STATUS DISPLAY FUNCTION
// ============================================================================
void print_status() {
  Serial.print("Status: PWM=");
  Serial.print(pwm_duty_cycle);
  Serial.print("% | Digital_Out=");
  Serial.println(digital_output_state ? "ON" : "OFF");
}

// ============================================================================
// HEARTBEAT FUNCTION
// ============================================================================
void send_heartbeat() {
  unsigned long current_time = millis();
  
  // Send heartbeat every 5000 milliseconds (5 seconds)
  if (current_time - last_heartbeat_time >= 5000) {
    Serial.print("[HEARTBEAT] Running for ");
    Serial.print(current_time / 1000);
    Serial.println(" seconds - System OK");
    
    // Blink the onboard LED to visually indicate heartbeat
    digitalWrite(LED_PIN, HIGH);        // Turn LED on
    delay(100);                          // Keep LED on for 100ms
    digitalWrite(LED_PIN, LOW);         // Turn LED off
    
    last_heartbeat_time = current_time;
  }
}
