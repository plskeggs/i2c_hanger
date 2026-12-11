/**
  I2C Bus Hanger

  This program will intentionally reset a target device when it is in the middle
  of an I2C transaction. The target device should perform I2C bus recovery on startup
  so that, regardless of the state of any attached I2C peripherals, it will always be able
  to recover at the start of operation and successfully resume communication with
  those I2C peripherals.

  This program does not monitor the behavior of the target after a reset to confirm
  that it did indeed recover. However, if it did not recover, generally speaking
  the target will likely stop trying to use the I2C bus -- either it shuts down due
  to a hardware fault, or it assumes hardware is broken and continues operation in
  a more limited capacity.

  If the target device does not perform any I2C transactions for reasons above,
  this program will wait indefinitely and will never thereafter assert target reset.

  As such, it is helpful for the user to monitor the target device, such as by
  watching a terminal program connected to it, to observe whether it recovered or not.
  Also, it is helpful to observe the terminal output from this program and observe
  the behavior of the LED. If the I2C bus activity has stopped, then the LED will
  remain set, indicating this program is waiting until the proper activity has resumed.
*/

#define MAX_BITS 100 // maximum number of SCL pulses to count before triggering reset
volatile int32_t scl_counts; // total SCL pulses
volatile int32_t sda_counts; // total SDA pulses
volatile int32_t xfer_bit_counts; // total SCL pulses since START condition
volatile int32_t xfer_bits_until_hang_i2c; // after this many clocks after START, reset the processor

const int scl_pin = 2; // Mag card R48
const int sda_pin = 3; // Mag card R46
const int rst_pin = 4; // Mag card TP20
const int trig_pin = 5; // Button to trigger hang sequence
const int hang_led = 13;

volatile bool hang_it;
volatile bool pending_reset;
volatile bool i2c_start;

void SCL_ISR(void) {
  ++scl_counts;
  if (pending_reset || !hang_it) {
    return;
  }
  if (i2c_start) {
    if (++xfer_bit_counts >= xfer_bits_until_hang_i2c) {
      hang_it = false;
      pending_reset = true;
      i2c_start = false;
      xfer_bit_counts = 0;
      digitalWrite(rst_pin, 0); // reset the target!
    }
  }
}

void SDA_ISR(void) {
    ++sda_counts;
    if (pending_reset || !hang_it) {
      return;
    }
    if (!digitalRead(sda_pin) && digitalRead(scl_pin)) { // START condition
      i2c_start = true;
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

  // Setup interrupts for SCL and SDA
  attachInterrupt(digitalPinToInterrupt(scl_pin), SCL_ISR, RISING);
  attachInterrupt(digitalPinToInterrupt(sda_pin), SDA_ISR, FALLING);
}

void loop() {
  // check for button press
  if (digitalRead(trig_pin) == 0) {
    // debounce it
    do {
      delay(200);
    } while(digitalRead(trig_pin) == 0);

    // advance the number of bits before the reset will happen
    xfer_bits_until_hang_i2c++;
    if (xfer_bits_until_hang_i2c > MAX_BITS) {
      xfer_bits_until_hang_i2c = 0;
    }

    // tell the ISRs to do their thing
    Serial.printf("Starting bus hang sequence on SCL %d...\n", xfer_bits_until_hang_i2c);
    digitalWrite(hang_led, 1);
    hang_it = true;
  }

  // give the target time to finish resetting
  if (pending_reset) {
    delay(50);
    digitalWrite(rst_pin, 1);
    digitalWrite(hang_led, 0);
    pending_reset = false;
    Serial.printf(" Reset complete.\nBus hung at SCL count %d; total SCLs: %d, SDAs: %d.\n",
      xfer_bits_until_hang_i2c, scl_counts, sda_counts);
  }
}
