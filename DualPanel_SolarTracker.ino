#include <Servo.h>
#include <AccelStepper.h>

/*
Arduino code for tracking and opening/closing of panels.
*/

// INITIALIZE COMPONENTS ---------------

// PINS ------------
const int pitch_pin = 2;
const int yaw_pin = 4;
const int pitch_pin_secondary = 13;
const int yaw_pin_secondary = 5;
const int button_pin = 12;
const int photo1 = A14; 
const int photo2 = A15; 
const int photo3 = A11; 
const int photo4 = A13; 

// ACTUATORS SETUP --------------
AccelStepper stepper(AccelStepper::DRIVER, 6, 7); // first num step, second dir
Servo servo_yaw; // servo setup for the main panel (panel with photoresistors and on top of the translational system)
Servo servo_pitch;
Servo servo_yaw_secondary; // servo setup for the secondary panel (stationary panel)
Servo servo_pitch_secondary;

// STATE VARIABLES / CONTROL -----------
enum State {TRACK, CLOSE, OPEN};
int state = TRACK;
bool has_finished_moving_close = false; // booleans to ensure we do not continously move the stepper
bool has_finished_moving_open = false;

// AUGMENTABLE VARIABLES ----------------
int servo_yaw_value = 90; // initial yaw value 90
int servo_pitch_value = 30; // initial pitch value 30
int servo_yaw_value_secondary = 90;
int servo_pitch_value_secondary = 30;
int tol = 30; // tolerance needed to spot a non-negligble light difference
unsigned long last_flip = 0; // variable which stores how long in ms since the last time we flipped between hemispheres
int flip_cooldown = 10000; // 10 seconds to prevent repetive flips
int flip_delay = 10; // this is the delay between 1 degree steps in motion during the flipping process
int general_delay = 25; // this is the delay between 1 degree steps in motion during the general movement function and the tracking process

void setup() {
  Serial.begin(9600); // purely for debugging
  
  // SERVO SETUP -------
  servo_yaw.attach(yaw_pin);  // attach yaw servo
  servo_pitch.attach(pitch_pin); // attach pitch servo
  servo_yaw_secondary.attach(yaw_pin_secondary);
  servo_pitch_secondary.attach(pitch_pin_secondary);

  servo_yaw.write(servo_yaw_value); // write initial values
  servo_pitch.write(servo_pitch_value);
  servo_yaw_secondary.write(servo_yaw_value_secondary);
  servo_pitch_secondary.write(servo_pitch_value_secondary);
  
  // STEPPER SETUP ----------
  stepper.setMaxSpeed(100);
  stepper.setAcceleration(100);

  // BUTTON SETUP -----------
  pinMode(button_pin, INPUT_PULLUP);
}

void flip_function_simul() { 
  /*
  ROTATIONAL SUBSYSTEM FUNCTION:
  
  Flip function that allows us to move between hemispheres.
  While loop and if statements are for the purpose of moving both servos simulatenously. 
  Note: since the two panels' movement are mimicking, we only need to do checks for one panel, and map changes two both

  min_target_yaw and max_target_yaw are configurable to avoid repetition in flipping
  logic is to simple invert yaw and pitch
  */
  
  int min_target_yaw = 0;
  int max_target_yaw = 180;

  int target_pitch = 180 - servo_pitch_value; // invert the current pitch value
  int target_yaw = (servo_yaw_value == 180) ? min_target_yaw : max_target_yaw; // invert the yaw value (leave a 10 degree offset to prevent repeating flips)
  
  while (target_pitch != servo_pitch_value || target_yaw != servo_yaw_value) { // increment current pitch until we reach desired
    delay(flip_delay);
    
    if (servo_pitch_value != target_pitch) {
      servo_pitch_value_secondary += (target_pitch > servo_pitch_value) ? 1 : -1;    
      servo_pitch_value += (target_pitch > servo_pitch_value) ? 1 : -1;  
      servo_pitch.write(servo_pitch_value);
      servo_pitch_secondary.write(servo_pitch_value_secondary);
    }

    if (servo_yaw_value != target_yaw) {
        servo_yaw_value_secondary += (target_yaw > servo_yaw_value) ? 1 : -1; 
        servo_yaw_value += (target_yaw > servo_yaw_value) ? 1 : -1;
        servo_yaw.write(servo_yaw_value);
        servo_yaw_secondary.write(servo_yaw_value_secondary);
    }
  }
}

void set_servos(int target_pitch, int target_yaw) {
  /*
  ROTATIONAL SUBSYSTEM FUNCTION:
  
  helper function for debugging and setting up for specific tests or verification, moves from current position to target pitch and yaw
  only for the main panel servos
  */

  while (target_pitch != servo_pitch_value || target_yaw != servo_yaw_value) {
    delay(general_delay);

    if (servo_pitch_value != target_pitch) {
      servo_pitch_value += (target_pitch > servo_pitch_value) ? 1 : -1;
      servo_pitch.write(servo_pitch_value);
    }

    if (servo_yaw_value != target_yaw) {
      servo_yaw_value += (target_yaw > servo_yaw_value) ? 1 : -1;
      servo_yaw.write(servo_yaw_value);
    }
  }
  has_finished_moving_open = true;
}

void set_servos_secondary(int target_pitch, int target_yaw) {
  /*
  ROTATIONAL SUBSYSTEM FUNCTION:

  helper function for debugging and setting up for specific tests or verification, moves from current position to target pitch and yaw
  only for the secondary panel servos
  */

  while (target_pitch != servo_pitch_value_secondary || target_yaw != servo_yaw_value_secondary) {
    delay(general_delay);

    if (servo_pitch_value_secondary != target_pitch) {
      servo_pitch_value_secondary += (target_pitch > servo_pitch_value_secondary) ? 1 : -1;
      servo_pitch_secondary.write(servo_pitch_value_secondary);
    }

    if (servo_yaw_value_secondary != target_yaw) {
      servo_yaw_value_secondary += (target_yaw > servo_yaw_value_secondary) ? 1 : -1;
      servo_yaw_secondary.write(servo_yaw_value_secondary);
    }
  }
}

void set_servos_all(int target_pitch_main, int target_yaw_main, int target_pitch_secondary, int target_yaw_secondary) {
  /*
  ROTATIONAL SUBSYSTEM FUNCTION:

  helper function to set the servos of both panels to specific orientation of each, this function is needed over
  set_servos and set_servos_secondary, as it allows all 4 servos to move simulatenously, while using the two previous 
  functions would cause sequential movement
  */

  while (target_pitch_main != servo_pitch_value || target_yaw_main != servo_yaw_value || target_pitch_secondary != servo_pitch_value_secondary || target_yaw_secondary != servo_yaw_value_secondary) {
    delay(25);

    if (servo_pitch_value != target_pitch_main) {
      servo_pitch_value += (target_pitch_main > servo_pitch_value) ? 1 : -1;
      servo_pitch.write(servo_pitch_value);
    }

    if (servo_yaw_value != target_yaw_main) {
      servo_yaw_value += (target_yaw_main > servo_yaw_value) ? 1 : -1;
      servo_yaw.write(servo_yaw_value);
    }

    if (servo_pitch_value_secondary != target_pitch_secondary) {
      servo_pitch_value_secondary += (target_pitch_secondary > servo_pitch_value_secondary) ? 1 : -1;
      servo_pitch_secondary.write(servo_pitch_value_secondary);
    }

    if (servo_yaw_value_secondary != target_yaw_secondary) {
      servo_yaw_value_secondary += (target_yaw_secondary > servo_yaw_value_secondary) ? 1 : -1;
      servo_yaw_secondary.write(servo_yaw_value_secondary);
    }
    
  }
}

void set_stepper(int destination) {
  /*
  TRANSLATIONAL SUBSYSTEM FUNCTION:

  helper function to move the stepper x amount of steps to the destination
  */

  stepper.move(destination);
  while(stepper.distanceToGo() != 0) {
    stepper.run();
  }
}

void detach_all_servos() {
  /*
  ROTATIONAL + TRANSLATIONAL INTEGRATION FUNCTION:

  helper function to detach all servos necessary to ensure smooth movement of the stepper
  (Arduino uses hardware timers for the servos, and having 4 servos causes noticeable interrupts)
  */

  servo_yaw.detach();
  servo_pitch.detach();
  servo_yaw_secondary.detach();
  servo_pitch_secondary.detach();
}

void attach_all_servos() {
  /*
  ROTATIONAL + TRANSLATIONAL INTEGRATION FUNCTION:

  counterpart to the above helper function, additionally writes their last known positions
  */

  servo_yaw.attach(yaw_pin);
  servo_pitch.attach(pitch_pin);
  servo_yaw_secondary.attach(yaw_pin_secondary);
  servo_pitch_secondary.attach(pitch_pin_secondary);

  servo_yaw.write(servo_yaw_value);
  servo_pitch.write(servo_pitch_value);
  servo_yaw_secondary.write(servo_yaw_value_secondary);
  servo_pitch_secondary.write(servo_pitch_value_secondary);
}

void tracking() {
  /*
  ROTATIONAL + LIGHT DETECTION INTEGRATION SUBSYSTEM FUNCTION:

  main state which is the tracking mode of the system
  */

  delay(general_delay);

  // Map photoresistor readings to variables
  int A = analogRead(photo1); 
  int B = analogRead(photo2);
  int C = analogRead(photo3);
  int D = analogRead(photo4);
  
  // debugging  
  // Serial.print(A);
  // Serial.print(",");
  // Serial.print(B);
  // Serial.print(",");
  // Serial.print(C);
  // Serial.print(",");
  // Serial.println(D);

  // debugging
  // Serial.print("yaw:");
  // Serial.println(servo_yaw_value);
  // Serial.print("pitch:");
  // Serial.println(servo_pitch_value);
  

  int yaw_pos; // this variable stores the photoresistor values which would indicate that light is in the yaw direction, this is dependent on pitch since the orientation flips
  int yaw_neg; // opposite of above
  int dyaw; // differential between them

  if (servo_pitch_value <= 90) { // if in < 90 pitch hemisphere, then yaw_pos and neg are as follows
    yaw_pos = (A+B)/2;
    yaw_neg = (C+D)/2;
  }
  else {
    yaw_pos = (C+D)/2;
    yaw_neg = (A+B)/2;
  }
  dyaw = yaw_pos - yaw_neg;

  if (abs(dyaw) > tol) {
    if (yaw_pos > yaw_neg && servo_yaw_value > 0) {
      --servo_yaw_value;
      --servo_yaw_value_secondary;
    }
    else if (yaw_neg > yaw_pos && servo_yaw_value <= 179) {
      ++servo_yaw_value;
      ++servo_yaw_value_secondary;
    }
    else if (millis() - last_flip > flip_cooldown ) { // if yaw gets to 0 or 180, and we have passed the flip cooldown, flip to the opposite side to continue along opposite hemisphere
      flip_function_simul();
      last_flip = millis();
    }
    servo_yaw.write(servo_yaw_value);
    servo_yaw_secondary.write(servo_yaw_value_secondary);
  }

  // PITCH LOGIC ONLY --------------------------
  int pitch_neg = (B+D)/2; // unlike yaw these never change, since the orientation which refers to increasing the servo is always in the same direction as these photoresistors
  int pitch_pos = (A+C)/2;
  int dpitch = pitch_pos - pitch_neg; // differential of averaged pitch photoresistors

  if (abs(dpitch) > tol) {
    if (pitch_pos > pitch_neg && servo_pitch_value > 0) {
      --servo_pitch_value;
      --servo_pitch_value_secondary;
    }
    else if (servo_pitch_value < 179) {
      ++servo_pitch_value;
      ++servo_pitch_value_secondary;
    }
    servo_pitch.write(servo_pitch_value);
    servo_pitch_secondary.write(servo_pitch_value_secondary);
  }
}

void open() {
  /*
  ROTATIONAL + TRANSLATIONAL SUBSYSTEM FUNCTION:

  final state to move panels into position before tracking
  */

  detach_all_servos();
  set_stepper(-170);
  attach_all_servos();
  set_servos_all(90, 90, 90, 90);
  has_finished_moving_open = true;
}

void close() {
  /*
  ROTATIONAL + TRANSLATIONAL SUBSYSTEM FUNCTION:

  state which represents the "closing" function of the system, preventing dust accumulation
  */

  set_servos_all(0, 100, 180, 90);
  detach_all_servos();
  set_stepper(170);
  has_finished_moving_close = true;
  attach_all_servos();
}

void test_all() {
  /*
  ROTATIONAL SUBSYSTEM VERIFICATION FUNCTION:

  helper function which is used for proving motion across the full semisphere (used in a verification)
  */

  for (int i = 0; i < 180; i = i + 10) {
    set_servos(180, i);
    set_servos(0,i);
    Serial.print("yaw: ");
    Serial.println(servo_yaw_value);
  }
}

void loop() {
  /*
  FULL SYSTEM INTEGRATION:
  
  main loop w/ FSM to switch between tracking and opening/closing of panels.
  */
  
  bool current_button_state = digitalRead(button_pin);

  if (current_button_state == LOW) {
    state = (state + 1) % 3;
    
    delay(1000);
  }

  Serial.print("state:");
  Serial.println(state);

  switch (state) {
    case TRACK:
      tracking();
      has_finished_moving_close = false;
      has_finished_moving_open = false;

      break;
    case CLOSE:
      if (!has_finished_moving_close) {
        close();
      }
      
      break;
    case OPEN:
      if (!has_finished_moving_open) {
        open(); 
      }
    
      break;
  }

  // TRACKING TEST ONLY -------
  // delay(general_delay);
  // tracking();

  // STEPPER TEST ONLY -----------
  // set_stepper(-100);
  // delay(5000);
  // set_stepper(0);
  // delay(5000);

  // SERVO TESTING ONLY ----------

  // set_servos(0, 90);
  // Serial.print("yaw:");
  // Serial.println(servo_yaw_value);
  // Serial.print("pitch:");
  // Serial.println(servo_pitch_value);
  // delay(3000);

  // set_servos(90, 90);
  // Serial.print("yaw:");
  // Serial.println(servo_yaw_value);
  // Serial.print("pitch:");
  // Serial.println(servo_pitch_value);

  // delay(3000);
  // set_servos(180, 90);
  // Serial.print("yaw:");
  // Serial.println(servo_yaw_value);
  // Serial.print("pitch:");
  // Serial.println(servo_pitch_value);
  // delay(3000);
}
