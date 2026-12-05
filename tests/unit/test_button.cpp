/*
 * test_button.cpp - debounced start button (button.cpp)
 */

#include "button.h"
#include "config.h"
#include "test_framework.h"

static void setButton(int level) { mock::pins.input[START_BUTTON] = level; }

static void setUp() {
    mock::reset();
    // buttonPressed() keeps state in statics; leave it "released and settled".
    setButton(HIGH);
    delay(100);
    buttonPressed();
    delay(100);
}

static int countPresses(unsigned long ms, unsigned long pollEveryMs = 5) {
    int n = 0;
    for (unsigned long t = 0; t < ms; t += pollEveryMs) {
        n += buttonPressed();
        delay(pollEveryMs);
    }
    return n;
}

TEST(init_enables_internal_pullup) {
    buttonInit();
    CHECK_EQ(mock::pins.mode[START_BUTTON], INPUT_PULLUP);
}

TEST(not_pressed_returns_false) { CHECK_EQ(countPresses(500), 0); }

TEST(press_is_reported_once_while_held) {
    setButton(LOW);
    CHECK(buttonPressed());
    CHECK_EQ(countPresses(1000), 0);
}

TEST(second_press_after_release_is_reported) {
    setButton(LOW);
    CHECK(buttonPressed());
    delay(100);
    setButton(HIGH);
    CHECK(!buttonPressed());   // release is not a press
    delay(100);
    setButton(LOW);
    CHECK(buttonPressed());
}

TEST(contact_bounce_on_press_counts_once) {
    int presses = 0;
    const int bounce[] = {LOW, HIGH, LOW, HIGH, LOW};
    for (int level : bounce) {
        setButton(level);
        presses += buttonPressed();
        delay(5);
    }
    presses += countPresses(500);   // then held down
    CHECK_EQ(presses, 1);
}

TEST(contact_bounce_on_release_is_not_a_press) {
    setButton(LOW);
    CHECK(buttonPressed());
    delay(200);
    int presses = 0;
    const int bounce[] = {HIGH, LOW, HIGH, LOW, HIGH};
    for (int level : bounce) {
        setButton(level);
        presses += buttonPressed();
        delay(5);
    }
    presses += countPresses(500);   // then left released
    CHECK_EQ(presses, 0);
}

TEST(quick_repress_is_delayed_not_lost) {
    setButton(LOW);
    CHECK(buttonPressed());
    delay(200);
    setButton(HIGH);
    CHECK(!buttonPressed());
    delay(10);
    setButton(LOW);           // pressed again inside the 30 ms window
    CHECK(!buttonPressed());
    delay(30);
    CHECK(buttonPressed());   // picked up once the window has passed
}

TEST_MAIN("button", setUp)
