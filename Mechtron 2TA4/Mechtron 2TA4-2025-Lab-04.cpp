#include "mbed.h"
#include "LCD_DISCO_F429ZI.h"
#include "TS_DISCO_F429ZI.h"

#include "events/EventQueue.h"  // Include the Event Queue library
using namespace events;         // Use the EventQueue namespace
const float ref_voltage = 3.0f;

// Create an LCD object for controlling the LCD display
LCD_DISCO_F429ZI LCD;
// Create a touch screen object for obtaining touch input
TS_DISCO_F429ZI ts;
// Create a Ticker timer object for periodic task execution
Ticker ThermoTicker;
// Create a Timeout object for one-time delay tasks (e.g., debouncing)
Timeout timeout;
// Create an EventQueue object to safely execute code in the main thread (avoiding calling mutex functions in interrupts)
EventQueue queue; 

enum AppState{
    IDLE,
    FAN_ACCEL,
    FAN_MAX,
};
volatile AppState state = IDLE;   // Initialize to IDLE state

// Define two digital output LEDs to provide button press feedback
DigitalOut led1(PG_13);
DigitalOut led2(PG_14);

// Define an analog input object to read the LM35 temperature sensor value (connected to PA_0)
AnalogIn lm35(PA_0);

// Define a PWM output object for the fan to control its speed, assumed to be connected to PD_14
PwmOut fan(PD_14);

// Add an additional Timeout object for scheduling the fan acceleration function
Timeout fanAccelTimeout;

// Convert the analog value read from LM35 to temperature (dividing by 0.01 V, equivalent to multiplying by 100)
// and store it in the global variable temp
volatile double temp = lm35.read() / 0.01;

// Set the initial threshold to the current temperature (rounded) plus 1°C
double threshold = round(temp) + 1.0;

// Flag to indicate whether input is allowed, to prevent repeated triggers
bool canInput = true;

// Temperature reading function: update the global variable temp (in °C)
void readThermometer() {
    temp = lm35.read() / 0.01; // Read the LM35 analog value and convert it to temperature
}

// Function to re-enable input: set canInput to true, allowing subsequent input
void ToggleInput()
{
    canInput = true;
}

// Update temperature display function: call the temperature reading function via the event queue in the main thread and clear the screen
void updateTemp()
{
    queue.call(readThermometer); // Place the temperature reading operation into the event queue to be executed in the main thread
    LCD.Clear(LCD_COLOR_WHITE);  // Clear the LCD screen and set the background to white
}

// New fan acceleration function: increment the PWM duty cycle at fixed intervals to achieve smooth acceleration
void fanAccel() {
    // Only execute acceleration if the state is still FAN_ACCEL
    if(state == FAN_ACCEL) {
        double duty = fan.read(); // Get the current PWM duty cycle
        // If the duty cycle has not reached 1.0, then increase it
        if(duty < 1.0) {
            duty += 0.05;         // Increase by 5% each time
            if(duty > 1.0) {      // Prevent exceeding the maximum value
                duty = 1.0;
            }
            fan.write(duty);       // Write the new PWM duty cycle
            // Schedule the next acceleration using Timeout with a 100ms interval
            fanAccelTimeout.attach(&fanAccel, 100ms);
            led1 = 1;
            led2 = 0;
        } else {
            // After reaching the maximum duty cycle, switch to FAN_MAX state
            state = FAN_MAX;
            led1 = 0;
            led2 = 1;
        }
    }
}

// main() function: program entry point, running in the main thread
int main()
{
    // Start the Ticker to call updateTemp() every 500ms for periodic temperature display updates
    ThermoTicker.attach(&updateTemp, 500ms);
    // Create a thread specifically to handle tasks in the event queue
    Thread eventThread;
    eventThread.start(callback(&queue, &EventQueue::dispatch_forever));
    
    // Set the LCD font and text color
    LCD.SetFont(&Font20);
    LCD.SetTextColor(LCD_COLOR_BLUE);

    // Define a structure for the touch screen state to store touch information
    TS_StateTypeDef TS_State;
    // Initialize the touch screen using the LCD's X and Y dimensions
    ts.Init(LCD.GetXSize(), LCD.GetYSize());

    // Main loop: continuously update the display and handle touch input
    while (1) {

        uint8_t sensorText[20]; // Define a buffer to store the sensor temperature string
        // Separate temperature into integer and decimal parts for formatted display
        int tempInt = (int)temp; // Get the integer part of the temperature
        int tempDecimal = (int)(fabs((temp - tempInt) * 10)); // Get the decimal part (one digit)

        // If the temperature is negative and the integer part is 0, manually add a negative sign
        if (temp < 0 && tempInt == 0)
        {
            sprintf((char *)sensorText, "Sensor: -%d.%01dC", abs(tempInt), tempDecimal);
        } else
        {
            sprintf((char *)sensorText, "Sensor: %d.%01dC", tempInt, tempDecimal);
        }
        // Display the sensor temperature on the LCD at coordinates (0, 60)
        LCD.DisplayStringAt(0, 60, (uint8_t *)&sensorText, LEFT_MODE);

        uint8_t threshText[20]; // Define a buffer to store the threshold string
        int threshInt = (int)threshold; // Get the integer part of the threshold
        int threshDecimal = (int)(fabs((threshold - threshInt) * 10)); // Get the decimal part (one digit)

        // Handle negative values similarly and format the threshold string
        if (threshold < 0 && threshInt == 0)
        {
            sprintf((char *)threshText, "Thresh: -%d.%01dC", abs(threshInt), threshDecimal);
        } else
        {
            sprintf((char *)threshText, "Thresh: %d.%01dC", threshInt, threshDecimal);
        }
        // Display the threshold information on the LCD at coordinates (0, 80)
        LCD.DisplayStringAt(0, 80, (uint8_t *)&threshText, LEFT_MODE);

        // Get the current touch screen state information
        ts.GetState(&TS_State);
        // If touch is detected and input is allowed
        if ((TS_State.TouchDetected) && canInput)
        {
            // If the touch position is within the '+' button area (coordinate range check)
            if ((TS_State.X > 20) && (TS_State.X < 80) &&
            (TS_State.Y < 125) && (TS_State.Y > 65))
            {
                led1 = 1;          // Light up LED1 as button press feedback
                threshold += 0.5;  // Increase the threshold by 0.5°C
                LCD.FillRect(20, 190, 60, 65); // Fill a rectangle on the LCD to show the button press visual effect
                canInput = false;  // Disable input to prevent repeated triggers
                timeout.attach(&ToggleInput, 500ms); // Re-enable input after 500ms
            }
            // If the touch position is within the '-' button area (coordinate range check)
            else if ((TS_State.X > LCD.GetXSize() - 80) && (TS_State.X < LCD.GetXSize() - 20) &&
            (TS_State.Y < 125) && (TS_State.Y > 65))
            {
                led2 = 1;          // Light up LED2 as button press feedback
                threshold -= 0.5;  // Decrease the threshold by 0.5°C
                LCD.FillRect(LCD.GetXSize() - 80, 190, 60, 65); // Fill a rectangle to show the button press effect
                canInput = false;  // Disable input
                timeout.attach(&ToggleInput, 500ms); // Re-enable input after 500ms
            }
        } 
        else
        {
            // If no touch is detected or input is not allowed, turn off the LEDs
            led1 = 0;
            led2 = 0;

            // Draw the '+' button outline by drawing its lines
            LCD.FillRect(20, 220, 60, 10);  // Draw a horizontal line
            LCD.FillRect(45, 195, 10, 60);  // Draw a vertical line

            // Draw the '-' button outline by drawing its horizontal line
            LCD.FillRect(LCD.GetXSize() - 80, 220, 60, 10);  // Draw a horizontal line
        }
        switch(state) {
            case IDLE:
                // Ensure the fan is turned off in the IDLE state
                fan.write(0.0);
                led1 = led2 = 0;
                // When the temperature exceeds the threshold, switch to the FAN_ACCEL state
                if(temp > threshold) {
                    state = FAN_ACCEL;
                    fan.write(0.1);                // Set the initial duty cycle to 0.1
                    // Schedule the fanAccel() function using Timeout to increment the PWM duty cycle at fixed intervals
                    fanAccelTimeout.attach(&fanAccel, 100ms);
                }
                break;
            case FAN_ACCEL:
                // If the temperature falls to or below the threshold, stop acceleration, turn off the fan, and revert to the IDLE state
                if(temp <= threshold) {
                    fanAccelTimeout.detach();
                    fan.write(0.0);
                    state = IDLE;
                    // For testing purposes: clear LED feedback
                    led1 = led2 = 0;
                }
                // Otherwise, the acceleration process is controlled by the fanAccel() function
                break;
            case FAN_MAX:
                // Maintain the fan at full speed in the FAN_MAX state
                fan.write(1.0);
                // When the temperature falls to or below the threshold, turn off the fan and revert to the IDLE state
                if(temp <= threshold) {
                    fan.write(0.0);
                    state = IDLE;
                }
                break;
            default:
                break;
        }        
    }
}
