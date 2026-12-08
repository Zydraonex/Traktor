#include <Arduino.h>

// --- Pin Definitions ---
// Outputs: N-Channel MOSFET drivers
constexpr uint8_t PIN_HUPE_OUT = 3;   // PWM (Timer2B, ~490 Hz)
constexpr uint8_t PIN_VL       = 4;   // Vorne Links
constexpr uint8_t PIN_VR       = 7;   // Vorne Rechts
constexpr uint8_t PIN_HL       = 8;   // Hinten Links
constexpr uint8_t PIN_HR       = 12;  // Hinten Rechts
// Power output (motor MOSFETs), always on while MCU is powered.
// Driven on BOTH pins so one firmware runs on both PCB revisions:
//   rev1 board: R15 on D13 (motor twitches during bootloader LED blink)
//   rev2 board: R15 on D10 (D13 unconnected -> no twitch)
constexpr uint8_t PIN_PWR_OUT      = 10;  // rev2
constexpr uint8_t PIN_PWR_OUT_REV1 = 13;  // rev1

// Inputs: active LOW (internal pull-up)
constexpr uint8_t PIN_HUPE_IN  = 2;
constexpr uint8_t PIN_BL       = 5;   // Blinker Links
constexpr uint8_t PIN_BR       = 6;   // Blinker Rechts
constexpr uint8_t PIN_LICHT    = 9;

// Analog: volume potentiometer for horn
constexpr uint8_t PIN_POT      = A0;

// --- FSM ---
enum class State : uint8_t {
    NO_BLINK,
    BLINK_LEFT,
    BLINK_RIGHT,
    HAZARD
};

static State fsmState  = State::NO_BLINK;
static bool  lightsOn  = false;  // toggled by Licht independently of blink state

// --- Blinker ---
constexpr uint16_t BLINK_PERIOD_MS = 333;   // half period -> ~90 flashes/min (ECE R6: 60..120)
static bool        blinkPhase      = false;
static uint32_t    lastBlinkTime   = 0;

// --- Button debounce ---
constexpr uint16_t DEBOUNCE_MS = 50;

struct Button {
    uint8_t  pin;
    uint8_t  rawPrev;
    uint8_t  stable;
    uint32_t lastChangeTime;
    bool     justPressed;
    bool     justReleased;
};

static Button btnHupe  = {PIN_HUPE_IN,  HIGH, HIGH, 0, false, false};
static Button btnBL    = {PIN_BL,       HIGH, HIGH, 0, false, false};
static Button btnBR    = {PIN_BR,       HIGH, HIGH, 0, false, false};
static Button btnLicht = {PIN_LICHT,    HIGH, HIGH, 0, false, false};

static void updateButton(Button &btn) {
    uint8_t raw = digitalRead(btn.pin);
    btn.justPressed  = false;
    btn.justReleased = false;
    if (raw != btn.rawPrev) {
        btn.lastChangeTime = millis();
        btn.rawPrev = raw;
    }
    if ((millis() - btn.lastChangeTime) >= DEBOUNCE_MS && raw != btn.stable) {
        btn.stable = raw;
        if (raw == LOW)  btn.justPressed  = true;
        if (raw == HIGH) btn.justReleased = true;
    }
}

// --- Flash+honk sequence: 2x front lights + 2x short honk ---
struct Sequence {
    bool     active;
    uint8_t  step;      // 0=on, 1=off, 2=on, 3=off
    uint32_t stepStart;
};
static Sequence seq = {false, 0, 0};
constexpr uint16_t SEQ_STEP_MS  = 200;
constexpr uint8_t  SEQ_HONK_VOL = 200;

static void tickSequence() {
    if (!seq.active) return;
    if (millis() - seq.stepStart >= SEQ_STEP_MS) {
        seq.stepStart = millis();
        if (++seq.step >= 4) { seq.active = false; seq.step = 0; }
    }
}

// Licht long-press state
static uint32_t lichtPressStart = 0;
static bool     lichtLongFired  = false;

// --- FSM transitions ---
static void enterState(State s) {
    if (s == fsmState) return;
    fsmState = s;
    // start every blink cycle with a full ON phase
    blinkPhase    = true;
    lastBlinkTime = millis();
}

static void updateFSM() {
    // Licht: short press (release < 2 s) → toggle lights; long press → flash+honk sequence
    if (btnLicht.justPressed) {
        lichtPressStart = millis();
        lichtLongFired  = false;
    }
    if (btnLicht.stable == LOW && !lichtLongFired && lichtPressStart != 0
            && (millis() - lichtPressStart) >= 2000) {
        lichtLongFired = true;
        seq            = {true, 0, static_cast<uint32_t>(millis())};
    }
    if (btnLicht.justReleased) {
        if (!lichtLongFired) lightsOn = !lightsOn;
        lichtPressStart = 0;
    }

    switch (fsmState) {
        case State::NO_BLINK:
            if      (btnBL.justPressed && btnBR.stable == LOW)     enterState(State::HAZARD);
            else if (btnBR.justPressed && btnBL.stable == LOW)     enterState(State::HAZARD);
            else if (btnBL.justPressed)                            enterState(State::BLINK_LEFT);
            else if (btnBR.justPressed)                            enterState(State::BLINK_RIGHT);
            break;

        case State::BLINK_LEFT:
            if      (btnBL.justPressed)                            enterState(State::NO_BLINK);
            else if (btnBR.justPressed)                            enterState(State::HAZARD);
            break;

        case State::BLINK_RIGHT:
            if      (btnBR.justPressed)                            enterState(State::NO_BLINK);
            else if (btnBL.justPressed)                            enterState(State::HAZARD);
            break;

        case State::HAZARD:
            if (btnBL.justPressed || btnBR.justPressed)            enterState(State::NO_BLINK);
            break;
    }
}

// --- Light outputs ---
static void applyLights() {
    if (millis() - lastBlinkTime >= BLINK_PERIOD_MS) {
        blinkPhase    = !blinkPhase;
        lastBlinkTime = millis();
    }

    bool vl, vr, hl, hr;
    switch (fsmState) {
        case State::NO_BLINK:     vl = vr = hl = hr = lightsOn;          break;
        case State::BLINK_LEFT:   vl = hl = blinkPhase; vr = hr = lightsOn;   break;
        case State::BLINK_RIGHT:  vr = hr = blinkPhase; vl = hl = lightsOn;   break;
        case State::HAZARD:       vl = vr = hl = hr = blinkPhase;        break;
        default:                  vl = vr = hl = hr = false;             break;
    }

    // sequence overrides front lights only
    if (seq.active) { vl = vr = (seq.step % 2 == 0); }

    digitalWrite(PIN_VL, vl);
    digitalWrite(PIN_VR, vr);
    digitalWrite(PIN_HL, hl);
    digitalWrite(PIN_HR, hr);
}

// --- Horn: level-sensitive PWM, volume from potentiometer ---
static void applyHorn() {
    if (seq.active && seq.step % 2 == 0) {
        analogWrite(PIN_HUPE_OUT, SEQ_HONK_VOL);
    } else if (btnHupe.stable == LOW) {
        uint8_t volume = static_cast<uint8_t>(analogRead(PIN_POT) >> 2);
        analogWrite(PIN_HUPE_OUT, volume);
    } else {
        analogWrite(PIN_HUPE_OUT, 0);
    }
}

// ============================================================

void setup() {
    pinMode(PIN_HUPE_OUT, OUTPUT);
    pinMode(PIN_VL,       OUTPUT);
    pinMode(PIN_VR,       OUTPUT);
    pinMode(PIN_HL,       OUTPUT);
    pinMode(PIN_HR,       OUTPUT);
    pinMode(PIN_PWR_OUT,      OUTPUT);
    pinMode(PIN_PWR_OUT_REV1, OUTPUT);
    digitalWrite(PIN_PWR_OUT,      HIGH);
    digitalWrite(PIN_PWR_OUT_REV1, HIGH);

    pinMode(PIN_HUPE_IN,  INPUT_PULLUP);
    pinMode(PIN_BL,       INPUT_PULLUP);
    pinMode(PIN_BR,       INPUT_PULLUP);
    pinMode(PIN_LICHT,    INPUT_PULLUP);
}

void loop() {
    updateButton(btnHupe);
    updateButton(btnBL);
    updateButton(btnBR);
    updateButton(btnLicht);

    tickSequence();
    updateFSM();
    applyLights();
    applyHorn();
}