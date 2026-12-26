#ifndef Pen_h
#define Pen_h
#include <ESP32Servo.h>
const int RETRACT_DISTANCE = 20;

#ifndef MURAL_SERVO_360
#define MURAL_SERVO_360 0
#endif

#if MURAL_SERVO_360
// Neutral stop pulse in microseconds for a 360° continuous-rotation servo.
#ifndef SERVO_360_STOP_US
#define SERVO_360_STOP_US 1500
#endif
// Pulse offset from SERVO_360_STOP_US for moving the pen toward the wall (down) / away (up).
// Negative offset matches the spin direction seen with servo->write(70) (< 90).
#ifndef SERVO_360_DOWN_OFFSET_US
#define SERVO_360_DOWN_OFFSET_US -150
#endif
#ifndef SERVO_360_UP_OFFSET_US
#define SERVO_360_UP_OFFSET_US 150
#endif
// Milliseconds of spin per calibration slider unit (the UI's +/- buttons step by 5 units).
#ifndef SERVO_360_STEP_MS
#define SERVO_360_STEP_MS 20
#endif
// Fallback travel time (ms) when pen calibration is confirmed without moving the slider.
#ifndef SERVO_360_MOVE_MS
#define SERVO_360_MOVE_MS 300
#endif
// Detaching PWM after sending the stop pulse prevents slow creep if STOP_US isn't exact.
#ifndef SERVO_360_DETACH_WHEN_STOPPED
#define SERVO_360_DETACH_WHEN_STOPPED 1
#endif
#endif

class Pen {
    private:
    Servo *servo;
    int penDistance = -1;
    int slowSpeedDegPerSec = 90;
    int currentPosition = 90;
#if MURAL_SERVO_360
    int lastCalibValue = 70;
    unsigned long totalCalibMs = 0;
    unsigned long moveMs = SERVO_360_MOVE_MS;
    bool penIsDown = false;
    void write360(int pulseUs);
    void runTimedMove(int pulseUs, unsigned long durationMs);
#endif
    public:
    Pen();
    void stop();
    void setRawValue(int rawValue);
    void setPenDistance(int value);
    void slowUp();
    void slowDown();
    bool isDown();
};
#endif