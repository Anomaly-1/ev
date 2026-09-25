#include <Servo.h>
#include <Encoder.h>

#define ESC_PIN 9
#define BUTTON_PIN 7
#define ENCODER_PIN_A 2
#define ENCODER_PIN_B 3

#define PULSES_PER_REV 100
#define QUADRATURE_MULTIPLIER 4
#define COUNTS_PER_REV (PULSES_PER_REV * QUADRATURE_MULTIPLIER) // 400

const float WHEEL_CIRCUMFERENCE_MM = 282.74; 
const float GEAR_RATIO = 1.0;                

Servo esc;
Encoder myEncoder(ENCODER_PIN_A, ENCODER_PIN_B);

struct Waypoint {
    float distance_mm;
    int throttle_us;
};

class EncoderTracker {
    private:
        Encoder* encoder;
        long startPosition;
        long targetPosition;
        bool isTracking;
        long oldPosition;
        unsigned long lastTime;
        long currentPosition;

    public:
        EncoderTracker(Encoder* enc) : encoder(enc), startPosition(0), targetPosition(0), isTracking(false) {
            oldPosition = 0;
            lastTime = millis();
            currentPosition = 0;
        }

        void update() {
            long newPosition = -(encoder->read()); 
            unsigned long currentTime = millis();
            currentPosition = newPosition; 

            if (newPosition != oldPosition) {
                oldPosition = newPosition;
                lastTime = currentTime;
            } else if (currentTime - lastTime > 100) {
                // Add RPM Logic if needed
            }
        }

        void reset() {
            update(); 
            startPosition = currentPosition;
            isTracking = false;
        }

        void setTarget(long distance_counts) {
            targetPosition = startPosition + distance_counts;
            isTracking = true;
        }

        bool isFinished() {
            if (!isTracking) return false;
            if (targetPosition >= startPosition) {
                return currentPosition >= targetPosition;
            } else {
                return currentPosition <= targetPosition;
            }
        }

        long getCurrentDistance() {
            return currentPosition - startPosition;
        }
};

EncoderTracker tracker(&myEncoder);

class Timer {
    private:
        unsigned long startTime;
        unsigned long duration;
        bool active;
    public:
        Timer() : startTime(0), duration(0), active(false) {}
        void start(unsigned long d) { duration = d; startTime = millis(); active = true; }
        bool isFinished() {
            if (!active) return false;
            if (millis() - startTime >= duration) { active = false; return true; }
            return false;
        }
        void stop() { active = false; }
};

enum SystemState {
    STATE_ARMING_1,          
    STATE_ARMING_2,          
    STATE_ARMING_3,          
    STATE_IDLE,              
    STATE_WAITING_TO_START,  
    STATE_RUNNING         
};

SystemState currentState = STATE_ARMING_1;
Timer setupTimer, actionTimer, debounceTimer;
int lastButtonState = HIGH;
bool debouncePending = false;

const int MAX_WAYPOINTS = 10;
Waypoint motionPath[MAX_WAYPOINTS];
int totalWaypoints = 0;
int currentWaypointIndex = 0;

long mmToCounts(float distance_mm) {
    float revolutions = (distance_mm / WHEEL_CIRCUMFERENCE_MM) * GEAR_RATIO;
    return (long)(revolutions * COUNTS_PER_REV);
}

void moveSequence() {
    tracker.reset();
    currentWaypointIndex = 0;

    // mm, throttle frequency
    motionPath[0] = { 100.0, 1600 }; 
    motionPath[1] = { 2000.0, 1700 };  
    motionPath[2] = { 2743.2, 1550 }; 
    // up to MAX_WAYPOINTS
    
    totalWaypoints = 3;

    tracker.setTarget(mmToCounts(motionPath[currentWaypointIndex].distance_mm));
    esc.writeMicroseconds(motionPath[currentWaypointIndex].throttle_us);
}

void setup() {
    Serial.begin(115200);
    esc.attach(ESC_PIN, 1000, 2000);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    esc.writeMicroseconds(1500);
    setupTimer.start(3000);
    Serial.println("System Initializing...");
}

void loop() {
    tracker.update();
    int currentButtonState = digitalRead(BUTTON_PIN);

    // Debounce and Safety Abort
    if (currentButtonState != lastButtonState) {
        debouncePending = true;
        debounceTimer.start(50);
    }

    if (debouncePending && debounceTimer.isFinished()) {
        if (currentButtonState == LOW) {
            if (currentState == STATE_RUNNING) {
                esc.writeMicroseconds(1500);
                currentState = STATE_IDLE;
            }
        } else {
            if (currentState == STATE_IDLE) {
                currentState = STATE_WAITING_TO_START;
                actionTimer.start(1500);
            }
        }
        lastButtonState = currentButtonState;
        debouncePending = false;
    }

    switch (currentState) {
        case STATE_ARMING_1:
            if (setupTimer.isFinished()) { esc.writeMicroseconds(1000); setupTimer.start(2000); currentState = STATE_ARMING_2; }
            break;
        case STATE_ARMING_2:
            if (setupTimer.isFinished()) { esc.writeMicroseconds(1500); currentState = STATE_ARMING_3; }
            break;
        case STATE_ARMING_3:
            currentState = STATE_IDLE;
            break;
        case STATE_IDLE:
            break;
        case STATE_WAITING_TO_START:
            if (actionTimer.isFinished()) {
                moveSequence();
                currentState = STATE_RUNNING;
            }
            break;
        case STATE_RUNNING:
            if (tracker.isFinished()) {
                currentWaypointIndex++;
                
                if (currentWaypointIndex < totalWaypoints) {
                    // Load next waypoint 
                    tracker.setTarget(mmToCounts(motionPath[currentWaypointIndex].distance_mm));
                    esc.writeMicroseconds(motionPath[currentWaypointIndex].throttle_us);
                } else {
                    // All waypoints completed
                    esc.writeMicroseconds(1500); 
                    currentState = STATE_IDLE;
                    Serial.print("Motion complete. Total distance (counts): ");
                    Serial.println(tracker.getCurrentDistance());
                }
            }
            break;
    }
}