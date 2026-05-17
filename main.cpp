#include "mbed.h"

// ========= Ultrasonic =========
DigitalOut trigPin(D2);
InterruptIn echoPin(D3); 
Timer echoTimer;         

// ========= Motor Driver =========
// شمال
DigitalOut IN1(D6);
DigitalOut IN2(D7);

// يمين
DigitalOut IN3(D8);
DigitalOut IN4(D9);

// ========= PWM =========
PwmOut ENA(D5);
PwmOut ENB(D10);

// ========= PID =========
float target = 15.0f;   // المسافة المطلوبة
float Kp     = 10.0f;   // معامل التحكم

// ========= Variables =========
volatile float carDistance = -1.0f; 

// ================= ISRs (Interrupt Service Routines) =================

// Triggered automatically when Echo pin goes HIGH
void echoRiseISR() {
    echoTimer.reset();
    echoTimer.start();
}

// Triggered automatically when Echo pin goes LOW
void echoFallISR() {
    echoTimer.stop();
    
    // Mbed OS 5 syntax for reading microseconds
    int duration = echoTimer.read_us();
    
    // تحويل إلى سم
    carDistance = duration * 0.0343f / 2.0f;
}

// ================= ULTRASONIC TRIGGER =================
void triggerSensor() {
    // تنظيف التريجر
    trigPin = 0;
    wait_us(2);

    // نبضة 10us
    trigPin = 1;
    wait_us(10);
    trigPin = 0;
}

// ================= MOTOR FUNCTIONS =================
void moveForward(float speedVal) {
    // شمال
    IN1 = 1;
    IN2 = 0;

    // يمين (معكوس)
    IN3 = 0;
    IN4 = 1;

    // تحويل PWM من 0-255 إلى 0-1
    float pwm = speedVal / 255.0f;

    ENA.write(pwm);
    ENB.write(pwm);
}

void stopCar() {
    IN1 = 0;
    IN2 = 0;

    IN3 = 0;
    IN4 = 0;

    ENA.write(0);
    ENB.write(0);
}

// ================= MAIN =================
int main() {
    // ربط الـ ISRs بـالـ InterruptIn
    echoPin.rise(&echoRiseISR);
    echoPin.fall(&echoFallISR);

    // تردد PWM = 1kHz
    ENA.period_us(1000);
    ENB.period_us(1000);

    printf("System Started...\n");

    while (true) {
        // 1. ابعت إشارة السونار
        triggerSensor();

        // 2. انتظر قليلاً حتى تعود الإشارة وتعمل الـ ISRs
        // Mbed OS 5 syntax: removed "ms" suffix
        ThisThread::sleep_for(60); 

        // 3. اقرأ المسافة التي تم تحديثها بواسطة الـ ISR
        float currentDistance = carDistance;

        printf("Distance: %.2f cm\n", currentDistance);

        // لو مفيش قراءة أو قراءة خاطئة
        if (currentDistance <= 0 || currentDistance > 400) {
            stopCar();
            continue;
        }

        // قريب جدًا (أمان)
        if (currentDistance < 5) {
            stopCar();
            continue;
        }

        // ========= PID =========
        float error = currentDistance - target;
        float speedValue = Kp * error;

        // حماية السرعة
        if (speedValue < 0) speedValue = 0;
        if (speedValue > 255) speedValue = 255;

        // ========= القرار =========
        if (error > 0) {
            moveForward(speedValue);
        } else {
            stopCar();
        }
    }
}