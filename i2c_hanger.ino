volatile int32_t scl_counts; // total SCL pulses
volatile int32_t sda_low_counts; // total SDA pulses low when SCL clocked
volatile int32_t scl_counts_to_hang_i2c; // after this many clocks, with SDA low, reset the processor

const int scl_pin = 2; // Mag card R48
const int sda_pin = 3; // Mag card R46
const int rst_pin = 4; // Mag card TP20
const int trig_pin = 5; // Button to trigger hang sequence
const int hang_led = 13;

volatile bool hang_it;
volatile bool pending_reset;
bool all_scls = true;

void SCL_ISR(void) {
  ++scl_counts;
  if (pending_reset || !hang_it) {
    return;
  }
  if (all_scls || (digitalRead(sda_pin) == 0)) {
    ++sda_low_counts;
    if (sda_low_counts >= scl_counts_to_hang_i2c) {
      digitalWrite(rst_pin, 0); // reset!
      sda_low_counts = 0;
      hang_it = false;
      pending_reset = true;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("I2C Bus Hanger v1.0");
  Serial.println("Press trigger button to hang the I2C bus.");

  // IO setup...
  pinMode(trig_pin, INPUT_PULLUP);
  pinMode(scl_pin, INPUT_PULLUP);
  pinMode(sda_pin, INPUT_PULLUP);
  pinMode(rst_pin, OUTPUT_OPENDRAIN);
  pinMode(hang_led, OUTPUT);

  digitalWrite(rst_pin, 1);
  digitalWrite(hang_led, 0);

  // Setup PC interrupt for SCL
  attachInterrupt(digitalPinToInterrupt(scl_pin), SCL_ISR, RISING);
}

void loop() {
  // put your main code here, to run repeatedly:
  if (pending_reset) {
    delay(50);
    digitalWrite(rst_pin, 1);
    digitalWrite(hang_led, 0);
    pending_reset = false;
    Serial.printf(" Reset complete.\nBus hung at SCL count %d; total SCLs: %d.\n", scl_counts_to_hang_i2c, scl_counts);
  }
  if (digitalRead(trig_pin) == 0) {
    do {
      delay(200);  
    } while(digitalRead(trig_pin) == 0);

    scl_counts_to_hang_i2c++;
    if (scl_counts_to_hang_i2c > 10) {
      scl_counts_to_hang_i2c = 0;
    }
    Serial.printf("Starting bus hang sequence on SCL %d...\n", scl_counts_to_hang_i2c);
    digitalWrite(hang_led, 1);
    hang_it = true;
  }
}
