#include "LCD_DISCO_F429ZI.h"
#include "mbed.h"
LCD_DISCO_F429ZI LCD;

constexpr int DEBOUNCE_DELAY_MS = 200; 

//  Define a Timeout object for each button
Timeout debounce_user_button;
Timeout debounce_external_button;

//  Mark whether the button is in the debounce state
volatile bool user_button_debouncing = false;
volatile bool external_button_debouncing = false;

// User button debounce callback
void debounce_user_button_callback() {
    user_button_debouncing = false;
}
//  external button debounce callback
void debounce_external_button_callback() {
    external_button_debouncing = false;
}
// define led and button
DigitalOut green_led(LED1);          
InterruptIn user_button(BUTTON1);   
InterruptIn external_button(PA_6, PullUp); 

// Define timers and random number generators
Timer reaction_timer;  // reaction timer
Timeout random_delay;  // random timer 
Ticker led_ticker;     // LED flicker timer

// Define state variable
enum AppState {
    PREGAME,  
    START,    
    GAME,    
    RESULT,    
    CHEATING  
};

AppState state = PREGAME;  //set up game with pregame

uint32_t reaction_time = 0;  // reaction time
uint32_t fastest_time = UINT32_MAX;  // the fatest reaction time
bool led_state = false;  // LED condition

void start_pregame();
void start_game();
void on_random_delay_end();
void show_result();
void reset_game();
void toggle_led();
void on_user_button_press();
void on_external_button_press();
void detect_cheating(); 

int main() {

    LCD.SetFont(&Font20);
    LCD.SetTextColor(LCD_COLOR_DARKBLUE);
    LCD.Clear(LCD_COLOR_WHITE);
    //Initialize button interrupt
    user_button.fall(&on_user_button_press);  //fall use button

    external_button.fall(&on_external_button_press);  //fall external button

    srand(time(NULL)); // random time
    start_pregame();
}
//twinkling of led
void toggle_led() {
    led_state = !led_state;
    green_led = led_state;
}

void start_pregame() {
    state = PREGAME;
    green_led = 0;  

    led_ticker.attach(callback(toggle_led), 100ms);  //the led light with frequency of 10Hz

    LCD.Clear(LCD_COLOR_WHITE);
    LCD.DisplayStringAt(0, 40, (uint8_t *)"Press to start", CENTER_MODE);
}

void start_game() {
    state = START;
    green_led = 0;  
    led_ticker.detach();  // stop led twinkled

    int delay = rand() % 4000 + 1000; // random time between 1 - 5 second. 
    random_delay.attach(callback(on_random_delay_end), std::chrono::milliseconds(delay));

    LCD.Clear(LCD_COLOR_WHITE);
    LCD.DisplayStringAt(0, 40, (uint8_t *)"Wait...", CENTER_MODE);

    char delay_info[20];

    sprintf(delay_info, "Delay: %d ms", delay);
    LCD.DisplayStringAt(0, 60, (uint8_t *)delay_info, CENTER_MODE); 
}

void on_random_delay_end() {
    state = GAME;
    green_led = 1;  
    reaction_timer.reset();  //reset timer 
    reaction_timer.start();  
    LCD.Clear(LCD_COLOR_WHITE); 
    LCD.DisplayStringAt(0, 40, (uint8_t *)"GO!", CENTER_MODE);
    LCD.DisplayStringAt(0, 80, (uint8_t *)"Press button now!", CENTER_MODE);
}

void show_result() {

    reaction_timer.stop();  
    // Record the time, start with the reaction_timer and the button is pressed
    reaction_time = std::chrono::duration_cast<std::chrono::milliseconds>(reaction_timer.elapsed_time()).count();

    // update fatest time
    if (reaction_time < fastest_time) {
        fastest_time = reaction_time;
    }

    state = RESULT;
    LCD.Clear(LCD_COLOR_WHITE);
    char text[50];
    sprintf(text, "current: %u ms", reaction_time);
    LCD.DisplayStringAt(0, 40, (uint8_t *)text, CENTER_MODE);
    sprintf(text, "Fastest: %u ms", fastest_time);
    LCD.DisplayStringAt(0, 60, (uint8_t *)text, CENTER_MODE);
}

void reset_game() {
    state = PREGAME;
    fastest_time = UINT32_MAX;
    reaction_time = 0;
    green_led = 0;
    reaction_timer.stop();
    random_delay.detach();
    led_ticker.detach();
    LCD.Clear(LCD_COLOR_WHITE);
    start_pregame();
}


void on_user_button_press() {
    if (user_button_debouncing) {
       
        return;
    }
// set the debounce condition
    user_button_debouncing = true;
//set the debounce about time difference
    debounce_user_button.attach(&debounce_user_button_callback, std::chrono::milliseconds(DEBOUNCE_DELAY_MS));

    switch (state) {
        case PREGAME:
            start_game();  
            break;

        case START:
            detect_cheating();
            break;

        case GAME:
            show_result();  
            break;

        case RESULT:
            start_pregame();  
            break;

        case CHEATING:
            start_pregame(); 
            break;
    }

}

void on_external_button_press() {
    reset_game();  
}

void detect_cheating() {
    state = CHEATING;  
    LCD.Clear(LCD_COLOR_WHITE);
    LCD.DisplayStringAt(0, 40, (uint8_t *)"Cheating!", CENTER_MODE);
    green_led = 0;

    led_ticker.detach();
    led_ticker.attach(callback(toggle_led), 500ms); 
    reaction_timer.stop();
    random_delay.detach(); 
}