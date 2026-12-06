/*Simon Says - Arduino Memory Game
COMP 120 Project 2
Lauryn, Mary, Meescha, Kiara
December 2nd, 2026

Wiring:
Left LED (green) -> pin 7 through 220 ohm resistor to GND
Left button -> pin 6 and GND (internal pull-up resistor, set with INPUT_PULLUP)
Right LED (red) -> pin 5 through 220 ohm resistor to GND
Right button -> pin 4 and GND (internal pull-up resistor, set with INPUT_PULLUP)
Piezo speaker (+ side) -> pin 3, - side to GND*/

//-------------------------------------------------------------
// PINS
//-------------------------------------------------------------
const int LEFT_LED_PIN = 7; //green
const int LEFT_BUTTON_PIN = 6;
const int RIGHT_LED_PIN = 5; //red
const int RIGHT_BUTTON_PIN = 4;
const int PIEZO_PIN = 3; //piezo speaker

//-------------------------------------------------------------
// SIDES
//-------------------------------------------------------------
const int SIDE_LEFT = 0;
const int SIDE_RIGHT = 1;
const int SIDE_NONE = -1;

//-------------------------------------------------------------
// ROUND RESULTS
//-------------------------------------------------------------
const int ROUND_PASSED = 0;
const int ROUND_WRONG = 1;
const int ROUND_TIMEOUT = 2;

//-------------------------------------------------------------
// GAME SETTINGS
//-------------------------------------------------------------
const int MAX_LENGTH = 50; //max steps for note sequence
const int LIGHT_ON_MS  = 250; //ms to refer to milliseconds - time for light on
const int LIGHT_OFF_MS = 250; // time for light off
const unsigned long TIMEOUT_MS = 3000; // how long the player needs to push button
const int PAUSE_MS = 800; //pause at the start of each level
const int DEBOUNCE_MS = 30; //wait time for usual button fluctuation 
const int NOTE_GAP_MS = 50; // short silence after note

//-------------------------------------------------------------
// NOTES (HZ) - used online resource to find ideal Hz values based on musical notes
//-------------------------------------------------------------
const int NOTE_C4 = 262;
const int NOTE_E4 = 330;
const int NOTE_G4 = 392;
const int NOTE_C5 = 523;
const int NOTE_E5 = 659;
const int NOTE_G5 = 784;
const int NOTE_C6 = 1047;
const int ERROR_TONE = 150;

//-------------------------------------------------------------
// FUNCTION PROTOTYPES - list of all functions, defining here for easier read of code
//-------------------------------------------------------------
//--Game Flow--
void wait_for_start();
int play_game();
int extend_sequence(int sequence[], int length);
void show_sequence(int sequence[], int length);
int get_player_response(int sequence[], int length);
void report_loss(int result);
int update_best_score(int score);
void print_summary(int score, int best);

//--Buttons and LEDs--
int read_button();
int wait_for_press(unsigned long time_out_ms);
void hold_until_release(int side);
void flash_side(int side);

//--Misc Necessary--
int led_pin_for(int side);
int button_pin_for(int side);
int tone_for(int side);
char side_to_char(int side);

//--Sounds--
void play_note(int frequency, int duration_ms);
void play_intro_tune();
void play_success_sound();
void play_error_sound();
void play_game_over_tune();

//-------------------------------------------------------------
// SETUP - function runs once and starts serial communication and sets pin modes
//-------------------------------------------------------------
void setup () {
  Serial.begin(9600); // start the serial monitor
  pinMode(LEFT_LED_PIN, OUTPUT); //green led = output
  pinMode(RIGHT_LED_PIN, OUTPUT); // red led = output
  pinMode(PIEZO_PIN, OUTPUT); //piezo(sound machine) = output
  pinMode(LEFT_BUTTON_PIN, INPUT_PULLUP); // left button = input with pull-up(turning on built in resistor)
  pinMode(RIGHT_BUTTON_PIN, INPUT_PULLUP); // right button = input with pull-up
}

//-------------------------------------------------------------
// LOOP - runs one complete game, then starts over
//-------------------------------------------------------------
void loop () {
  wait_for_start(); // wait for a button to be pressed to begin
  int score = play_game(); // player until player loses
  int best = update_best_score(score); // update the highest score
  play_game_over_tune(); // play the failing notes
  print_summary(score, best); // print results
}

//-------------------------------------------------------------
// WAIT FOR START - waits for a button press & release, starts random generator
//-------------------------------------------------------------
void wait_for_start() {
  Serial.println(); //blank line
  Serial.println("Press either button to start a new game.");

  while (read_button() == SIDE_NONE) { // wait for a press cond
    //wait for game to start
  }

  while (read_button() != SIDE_NONE) { // wait for release cond
    //wait for release
  }

  delay(DEBOUNCE_MS); //letting button settle
  randomSeed(micros()); //random generates a new sequence every game
}

//-------------------------------------------------------------
// PLAY GAME - plays level until the player loses, returns the # of levels completed
//-------------------------------------------------------------
int play_game() {
  int sequence[MAX_LENGTH]; //array that stores the pattern (up to 50 steps)
  int length = 0; // starts empty

  Serial.println("Game starting...");
  play_intro_tune(); // plays intro tune CEGC

  while (length < MAX_LENGTH) { // keep going until 50 steps
    length = extend_sequence(sequence, length); // add one randon step

    Serial.println();
    Serial.print("Level "); // printing level/round 
    Serial.print(length);
    Serial.println(":");

    delay(PAUSE_MS); // 0.8s pause
    show_sequence(sequence, length); // shows the sequence/pattern

    int result = get_player_response(sequence, length); // player's turn to replay the pattern
    if(result != ROUND_PASSED) { // if player messed up
      report_loss(result); // report the result from the game
      return  length - 1; // update round (lost the most recent round so -1)
    }

    Serial.print("Correct! Move to Level "); // player got it right
    Serial.print(length + 1); // since correct add one more to length
    Serial.println("!");
    play_success_sound(); // play success tune then repeat the loop
  }
  return length; // player beat all 50 levels
}

//-------------------------------------------------------------
// EXTEND SEQUENCE - adds one random step (L or R) and returns the new length
//-------------------------------------------------------------
int extend_sequence(int sequence[], int length) {
  sequence[length] = random(2); // 0 = left, 1 = right, randomly chosen
  return length + 1; // sequence is one step longer
}

//-------------------------------------------------------------
// SHOW SEQUENCE - flashes the sequence on the LEDs and prints it
//-------------------------------------------------------------
void show_sequence(int sequence[], int length) {
  Serial.print("LED sequence: "); //start printout line
  for (int i = 0; i < length; i++){ //going through each step
    Serial.print(side_to_char(sequence[i])); //print L or R
    flash_side(sequence[i]); // flash LED + tone
    delay(LIGHT_OFF_MS); // gap with led and tone off
  }

  Serial.println(); // end the line
}

//-------------------------------------------------------------
// GET PLAYER RESPONSE - reads player's presses and compares them to given sequence
//-------------------------------------------------------------
int get_player_response(int sequence[], int length) {
  Serial.print("You pressed: ");

  for (int i = 0; i < length; i++) { // one press per step
    int pressed = wait_for_press(TIMEOUT_MS); // wait time for the player to press

    if (pressed == SIDE_NONE) { // if nothing pressed
      Serial.println();
      return ROUND_TIMEOUT; // timed out
    }

    Serial.print(side_to_char(pressed)); // print L or R

    if (pressed != sequence[i]) { //if wrong button pressed
      Serial.println();
      return ROUND_WRONG; // return wrong button pressed
    }
  }

  Serial.println(); // end the line
  return ROUND_PASSED; // passed this round, correct button pressed
}

//-------------------------------------------------------------
// REPORT LOSS - prints why the game ended and calls to play the error sound
//             - fn works when player either runs out of time or presses the wrong button
//-------------------------------------------------------------
void report_loss(int result) {
  if (result == ROUND_TIMEOUT) { // if ran out of time
    Serial.println("Too slow! No button pressed within 3 seconds. Game Over!");
  }
  else {
    Serial.println("Wrong! Game Over!"); // otherwise player pressed wrong button
  }
  play_error_sound(); // play error sound regardless of reason for loss
}

//-------------------------------------------------------------
// UPDATE BEST SCORE - remembers the best score throughout games, uses a static variable (researched)
//-------------------------------------------------------------
int update_best_score(int score) {
  static int best = 0; //this int keeps its value between calls, defined only w/in this function

  if (score > best) { // checking if this ame beat the record
    best = score; // if yes uodate the record
  }

  return best; // if not send back the best score
}

//-------------------------------------------------------------
// PRINT SUMMARY - prints the score and best score from rounds
//-------------------------------------------------------------
void print_summary(int score, int best) {
  Serial.print("Levels completed: ");
  Serial.println(score); // prints the score followed by a new line
  Serial.print("Best this session: ");
  Serial.println(best); // prints the best score, then the new line
}

//-------------------------------------------------------------
// READ BUTTON - returns which button is pressed right now - or none if none
//-------------------------------------------------------------
int read_button() {
  if(digitalRead(LEFT_BUTTON_PIN) == LOW) { // if left button pressed
    return SIDE_LEFT; // return 0
  }
  if(digitalRead(RIGHT_BUTTON_PIN) == LOW) { // if right button pressed 
    return SIDE_RIGHT; // return 1
  }

  return SIDE_NONE; // if neither return -1
}

//-------------------------------------------------------------
// WAIT FOR PRESS - waits up to the timeout for a press, returns side or no side 
//                - fn waits for the player to press a button for 3 seconds then returns which side is pressed
//-------------------------------------------------------------
int wait_for_press(unsigned long time_out_ms) {
  unsigned long start_time = millis(); // note the start time

  while(millis() - start_time < time_out_ms) { // loop keeps going until time runs outloop until the time is u
    int side = read_button(); // check the buttons to see which button is pressed
    if (side != SIDE_NONE) { // checking if sth is pressed (if not, loop back)
      delay(DEBOUNCE_MS); // if button is pressed, wait to let the button settle
      hold_until_release(side); // lights the led and plays tone until the player lets go
      return side; // return the side that is pressed
    }
  }
  return SIDE_NONE; //time ran out
}

//-------------------------------------------------------------
// HOLD UNTIL RELEASE - keeps the LED and tone on while the button is held
//                    - determines what happens while the player is holding a button during their turn
//-------------------------------------------------------------
void hold_until_release(int side) {
  digitalWrite(led_pin_for(side), HIGH); // turn on the given side's LED
  tone(PIEZO_PIN, tone_for(side)); // play the tone associated with that side

  while (digitalRead(button_pin_for(side)) == LOW) { //loop waiting for player to release the button
    // wait for release
  }

  noTone(PIEZO_PIN); // turn off tone that was playing
  digitalWrite(led_pin_for(side), LOW); // turn off the LED
  delay(DEBOUNCE_MS); // wait for debounce so the release doesn't count as another press
}

//-------------------------------------------------------------
// FLASH SIDE - turns one LED and its tone on for 250 ms, then off
//            - used to show how the game shows a step of the pattern
//-------------------------------------------------------------
void flash_side(int side) {
  digitalWrite(led_pin_for(side), HIGH); // turn on the side's LED
  tone(PIEZO_PIN, tone_for(side), LIGHT_ON_MS); // starts note for 0.25s
  delay(LIGHT_ON_MS); //wait for 0.25s
  digitalWrite(led_pin_for(side), LOW); //turn LED off
}

//-------------------------------------------------------------
// LED PIN FOR - returns the LED pin for a side
//             - used so the code knows which light to turn on/off
//-------------------------------------------------------------
int led_pin_for(int side) {
  if (side == SIDE_LEFT) { // is the side left?
    return LEFT_LED_PIN; // return pin 7
  }
  return RIGHT_LED_PIN; // return pin 5
}

//-------------------------------------------------------------
// BUTTON PIN FOR - returns the button pin for a side
//                - so the code knows which button to read
//-------------------------------------------------------------
int button_pin_for(int side) {
  if (side == SIDE_LEFT) {
    return LEFT_BUTTON_PIN; // return pin 6
  }

  return RIGHT_BUTTON_PIN; // return pin 4
}

//-------------------------------------------------------------
// TONE FOR - returns the tone frequency for a side
//          - used so that each LED or button has its own sound
//-------------------------------------------------------------
int tone_for(int side) {
  if (side == SIDE_LEFT) { // if left side return lower note 
    return NOTE_C5;
  }

  return NOTE_G5; // otherwise right side return higher note
}

//-------------------------------------------------------------
// SIDE TO CHAR - converts a side to L or R for printing sequence of LED
//              - implemented so the pattern prints in a readable way in the Serial Monitor
//-------------------------------------------------------------
char side_to_char(int side) {
  if (side == SIDE_LEFT) {
    return 'L'; //return 'L' if 0
  }

  return 'R'; // return 'R' otherwise (if 1)
}

//-------------------------------------------------------------
// PLAY NOTE - plays one note for a set time, adds a small gap
//		     - base function used in other functions to play sounds
//-------------------------------------------------------------
void play_note(int frequency, int duration_ms) {
  tone(PIEZO_PIN, frequency, duration_ms); //start the note
  delay(duration_ms + NOTE_GAP_MS); // waiting for note + short gap
  noTone(PIEZO_PIN); // making sure sound is off
}

//-------------------------------------------------------------
// PLAY INTRO TUNE - rising notes at the start of the game
//-------------------------------------------------------------
void play_intro_tune () {
  play_note(NOTE_C5, 150);
  play_note(NOTE_E5, 150);
  play_note(NOTE_G5, 150);
  play_note(NOTE_C6, 300); // final note longer to indicate game starting
}

//-------------------------------------------------------------
// PLAY SUCCESS SOUND - two quick high notes after a correct round is played
//-------------------------------------------------------------
void play_success_sound() {
  play_note(NOTE_E5, 100); // short note 0.1s
  play_note(NOTE_G5, 150); // longer higher note 0.15s
}

//-------------------------------------------------------------
// PLAY ERROR SOUND - one long low buzz when the player loses the round
//-------------------------------------------------------------
void play_error_sound () {
  play_note(ERROR_TONE, 600); // low Hz sound for 0.6s
}

//-------------------------------------------------------------
// PLAY GAME OVER TUNE - falling notes that signal the end of the game completely
//-------------------------------------------------------------
void play_game_over_tune () {
  play_note(NOTE_G4, 300);
  play_note(NOTE_E4, 300);
  play_note(NOTE_C4, 600);
}
