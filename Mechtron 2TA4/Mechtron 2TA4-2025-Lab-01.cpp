#include "mbed.h"

DigitalOut led3(PG_13); //class to led
DigitalOut led4(PG_14);

InterruptIn userButton(BUTTON1); // class to the blue button1
Ticker timer;

int state = 0;  //initialize the state and timecounter
int timerCounter = 0; 

void SetState() {
    if (state != 1) {
        state = 1; // state change between 1 and 2 from 0
    } else {
        state = 2;
    }
    timerCounter = 0; 
}

void TimerISR() {

    if (state == 0) {
        led3 = 0; 
        led4 = timerCounter % 2; 
    } else if (state == 1) {
        if (timerCounter % 2 == 0) {
            led3 = 0; led4 = 1;
        } else {
            led3 = 1; led4 = 0;
        }
         
    } else {
        if (timerCounter % 4 == 0) {
            led3 = 0; led4 = 1;
        } else if (timerCounter % 4 == 1) {
            led3 = 0; led4 = 0;
        } else if (timerCounter % 4 == 2) {
            led3 = 1; led4 = 0;
        } else {
            led3 = 0; led4 = 0;
        }
    }

    timerCounter++; 
}

int main() {
    userButton.fall(&SetState);  //call the function by function pointer connect the function with fall of button
    timer.attach(&TimerISR, 1s); // run the function per second
    __enable_irq(); 

    while (true) {

    }
}




