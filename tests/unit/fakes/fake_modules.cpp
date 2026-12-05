#include "fake_modules.h"

#include <Wire.h>

#include "button.h"
#include "camera_logger.h"
#include "claw.h"
#include "config.h"
#include "distance_sensors.h"
#include "rod.h"
#include "test_framework.h"

Claw upperClaw = {AIN1, AIN2, PWMA, -1, true};
Claw lowerClaw = {BIN1, BIN2, PWMB, -1, true};

namespace fake {

ModuleState m;

void reset() {
    m = ModuleState();
    upperClaw.isClawOpen = true;
    lowerClaw.isClawOpen = true;
}

int countCalls(const std::string &call) {
    int n = 0;
    for (const std::string &c : m.calls) n += (c == call);
    return n;
}

int indexOf(const std::string &call, int startAt) {
    for (int i = startAt; i < static_cast<int>(m.calls.size()); i++) {
        if (m.calls[i] == call) return i;
    }
    return -1;
}

}  // namespace fake

using fake::m;

static const char *nameOf(Claw *c) { return c == &upperClaw ? "upper" : "lower"; }

static bool nextResult(std::deque<bool> &q) {
    if (q.empty()) return true;
    bool v = q.front();
    q.pop_front();
    return v;
}

/* ---------- claw.h ---------- */

void clawInit() { m.calls.push_back("clawInit"); }

bool closeClaw(Claw *c) {
    m.calls.push_back(std::string("close ") + nameOf(c));
    bool ok = nextResult(c == &upperClaw ? m.upperClose : m.lowerClose);
    if (ok) c->isClawOpen = false;
    return ok;
}

bool openClaw(Claw *c) {
    m.calls.push_back(std::string("open ") + nameOf(c));
    bool ok = nextResult(c == &upperClaw ? m.upperOpen : m.lowerOpen);
    if (ok) {
        c->isClawOpen = true;
        if (upperClaw.isClawOpen && lowerClaw.isClawOpen) m.bothOpenSeen = true;
    }
    return ok;
}

void coastClaw(Claw *c) { m.calls.push_back(std::string("coast ") + nameOf(c)); }

void clawsStopAll() { m.calls.push_back("clawsStopAll"); }

/* ---------- rod.h ---------- */

void rodInit() { m.calls.push_back("rodInit"); }

void rodStop() { m.calls.push_back("rodStop"); }

bool moveRod(bool extending, bool lowerHolding) {
    m.calls.push_back(std::string("moveRod ") + (extending ? "extend" : "retract") +
                      (lowerHolding ? " lowerHolding" : " upperHolding"));
    if (!nextResult(m.rodResults)) return false;
    if (m.rodPhysics) {
        m.body = extending ? EXTENDED_MM : RETRACTED_MM;
        const int stroke = EXTENDED_MM - RETRACTED_MM;
        // The lower segment only moves when the lower claw is released.
        if (!lowerHolding) m.height += extending ? -stroke : stroke;
    }
    return true;
}

/* ---------- distance_sensors.h ---------- */

bool initDistanceSensors() {
    m.calls.push_back("initDistanceSensors");
    m.wireBegunBeforeDistInit = Wire.beginCalls > 0;
    return m.distInitResult;
}

int readBodyMm() { return m.bodyFails ? -1 : m.body; }

int readGroundMm() { return m.groundFails ? -1 : m.height; }

/* ---------- camera_logger.h ---------- */

bool cameraLoggerInit() {
    m.calls.push_back("cameraLoggerInit");
    return m.camInitResult;
}

bool captureImage(int heightMm, int bodyMm, bool climbingUp) {
    m.calls.push_back("capture h=" + std::to_string(heightMm) + " b=" + std::to_string(bodyMm) +
                      (climbingUp ? " up" : " down"));
    m.captures++;
    return m.captureResult;
}

/* ---------- button.h ---------- */

void buttonInit() { m.calls.push_back("buttonInit"); }

bool buttonPressed() {
    if (++m.buttonCalls > 100000) {
        throw testing::TestAbort{"buttonPressed() polled 100000 times - waiting forever?"};
    }
    if (m.buttonPresses.empty()) return false;
    bool v = m.buttonPresses.front();
    m.buttonPresses.pop_front();
    return v;
}
