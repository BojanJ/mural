#include "pen.h"
#include "board.h"

bool shouldStop(int currentDegree, int targetDegree, bool positive) {
    if (positive) {
        return currentDegree > targetDegree;
    } else {
        return currentDegree < targetDegree;
    }
}

void doSlowMove(Pen* pen, int startDegree, int targetDegree, int speedDegPerSec) {
    if (startDegree == targetDegree) {
        return;
    }

    auto startTime = millis();

    bool positive;
    if (targetDegree > startDegree) {
        positive = true;
    } else {
        positive = false;
    }

    auto currentDegree = startDegree;

    while (!(shouldStop(currentDegree, targetDegree, positive))) {
        pen->setRawValue(currentDegree);
        delay(10);

        auto currentTime = millis();
        auto deltaTime = currentTime - startTime;
        auto progressDegrees = int(double(deltaTime) / 1000 * speedDegPerSec);

        if (!positive) {
            progressDegrees = progressDegrees * -1;
        }

        currentDegree = startDegree + progressDegrees;
    }
    pen->setRawValue(targetDegree);
    delay(200);
}


#if MURAL_SERVO_360

void Pen::write360(int pulseUs) {
    if (!servo->attached()) {
        servo->attach(PEN_SERVO_PIN);
    }
    servo->writeMicroseconds(pulseUs);
}

void Pen::stop() {
    if (servo->attached()) {
        servo->writeMicroseconds(SERVO_360_STOP_US);
        delay(20); // Let one full 50 Hz frame brake the servo before optional detach
    }
#if SERVO_360_DETACH_WHEN_STOPPED
    if (servo->attached()) {
        servo->detach();
    }
    pinMode(PEN_SERVO_PIN, OUTPUT);
    digitalWrite(PEN_SERVO_PIN, LOW);
#endif
}

void Pen::runTimedMove(int pulseUs, unsigned long durationMs) {
    if (durationMs == 0) {
        return;
    }
    if (durationMs > 1500) {
        durationMs = 1500;
    }
    write360(pulseUs);
    delay(durationMs);
    stop();
}

Pen::Pen()
{
    servo = new Servo();
#if SERVO_360_DETACH_WHEN_STOPPED
    // Keep PWM idle LOW on boot so a 360° servo whose deadband isn't exactly
    // SERVO_360_STOP_US does not twitch at startup.
    pinMode(PEN_SERVO_PIN, OUTPUT);
    digitalWrite(PEN_SERVO_PIN, LOW);
#else
    servo->attach(PEN_SERVO_PIN);
    stop();
#endif
    currentPosition = 90;
    lastCalibValue = 70;
    totalCalibMs = 0;
    moveMs = SERVO_360_MOVE_MS;
    penIsDown = false;
}

void Pen::setRawValue(int rawValue) {
    // PenCalibrationScreen sends 70 on mount and decrements as slider increases (70 -> 0).
    // Convert each change into a short bounded timed pulse instead of leaving the servo spinning.
    int delta = lastCalibValue - rawValue; // > 0 = toward wall (down), < 0 = away (up)
    lastCalibValue = rawValue;
    currentPosition = rawValue;

    if (delta == 0) {
        stop();
        return;
    }

    unsigned long durationMs = (unsigned long)(delta > 0 ? delta : -delta) * SERVO_360_STEP_MS;
    // Keep HTTP-triggered calibration nudges brief to prevent carriage jams or watchdog trips.
    if (durationMs > 400) {
        durationMs = 400;
    }

    if (delta > 0) {
        runTimedMove(SERVO_360_STOP_US + SERVO_360_DOWN_OFFSET_US, durationMs);
        totalCalibMs += durationMs;
    } else {
        runTimedMove(SERVO_360_STOP_US + SERVO_360_UP_OFFSET_US, durationMs);
        totalCalibMs = (durationMs >= totalCalibMs) ? 0 : (totalCalibMs - durationMs);
    }
}

void Pen::setPenDistance(int value) {
    Serial.println("360 servo calibrated (raw=" + String(value) + ", totalCalibMs=" + String(totalCalibMs) + ")");
    this->penDistance = value;
    this->moveMs = (totalCalibMs >= 40) ? (totalCalibMs > 1500 ? 1500 : totalCalibMs) : SERVO_360_MOVE_MS;
    this->penIsDown = true;
}

void Pen::slowUp() {
    if (penDistance == -1) {
        throw std::invalid_argument("not ready");
    }
    if (!penIsDown) {
        return;
    }
    runTimedMove(SERVO_360_STOP_US + SERVO_360_UP_OFFSET_US, moveMs);
    delay(50);
    penIsDown = false;
    currentPosition = 90;
}

void Pen::slowDown() {
    if (penDistance == -1) {
        throw std::invalid_argument("not ready");
    }
    if (penIsDown) {
        return;
    }
    runTimedMove(SERVO_360_STOP_US + SERVO_360_DOWN_OFFSET_US, moveMs);
    delay(50);
    penIsDown = true;
    currentPosition = penDistance;
}

bool Pen::isDown() {
    return penIsDown;
}

#else

Pen::Pen()
{
    servo = new Servo();
    servo->attach(PEN_SERVO_PIN);
    servo->write(70);
    currentPosition = 70;
}

void Pen::stop() {
    // No-op for standard 180° positional servo (holds commanded angle).
}

void Pen::setRawValue(int rawValue) {
    this->servo->write(rawValue);
    currentPosition = rawValue;
}

void Pen::setPenDistance(int value) {
    Serial.println("Pen distance angle set to " + String(value));
    this->penDistance = value;
}

void Pen::slowUp() {
    if (penDistance == -1) {
        throw std::invalid_argument("not ready");
    }

    doSlowMove(this, currentPosition, 90, slowSpeedDegPerSec);
    currentPosition = 90;
}

void Pen::slowDown() {
    if (penDistance == -1) {
        throw std::invalid_argument("not ready");
    }

    doSlowMove(this, currentPosition, penDistance, slowSpeedDegPerSec);
    currentPosition = penDistance;
}

bool Pen::isDown() {
    return currentPosition == penDistance;
}

#endif