#include "ThisThread.h"
#include "mbed.h"
#include "DebouncedInterrupt.h"

volatile bool run = true; 
Ticker ticker;

const float max_speed = 1.0;   
const float turn_speed = 0.6;  

DigitalIn sensor_left(PA_8);   
DigitalIn sensor_right(PA_0);  

DigitalOut in1(PF_5);  
DigitalOut in2(PF_3);  
DigitalOut in3(PF_1);  
DigitalOut in4(PC_15); 

PwmOut L_motor_pwm(PF_6); 
PwmOut R_motor_pwm(PA_3);

InterruptIn user_button(BUTTON1);

void SetMotorSpeedISR() {
    int left = sensor_left.read();
    int right = sensor_right.read();
        
    if (left == 0 && right == 0) {
        L_motor_pwm.write(max_speed);
        R_motor_pwm.write(max_speed);
    }
    else if (left == 1 && right == 0) {
        L_motor_pwm.write(turn_speed);
        R_motor_pwm.write(max_speed);
    }
    else if (left == 0 && right == 1) {
        L_motor_pwm.write(max_speed);
        R_motor_pwm.write(turn_speed);
    }
    else {
        L_motor_pwm.write(0);
        R_motor_pwm.write(0);
    }
}

int main() {
    in1 = 1;
    in2 = 0;
    in3 = 0;
    in4 = 1;
    
    L_motor_pwm.period(0.001f);
    R_motor_pwm.period(0.001f);

    ticker.attach(&SetMotorSpeedISR,20ms);
    
    while(true){
        ThisThread::sleep_for(20ms);
    }
    
}
