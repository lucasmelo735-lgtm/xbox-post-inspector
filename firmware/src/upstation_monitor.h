#pragma once
#include <Arduino.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "common.h"

#ifndef UPSTATION_SD
#define UPSTATION_SD 0
#endif
#if UPSTATION_SD && defined(ARDUINO_ARCH_RP2040)
#include <SPI.h>
#include <SdFat.h>
#define UPSTATION_HAS_SD 1
#else
#define UPSTATION_HAS_SD 0
#endif

inline int formatPostLine(char* out, size_t len, const SegmentData& e, uint64_t previous, uint32_t dropped) {
    const uint64_t delta = previous && e.timestamp >= previous ? e.timestamp - previous : 0;
    return snprintf(out, len, "%s: 0x%llx (+%llu.%03llu mS) [UP1 seq=%lu us=%llu dropped=%lu]\r\n",
        getStringForCodeFlavor(e.flavor), (unsigned long long)e.code,
        (unsigned long long)(delta / 1000), (unsigned long long)(delta % 1000),
        (unsigned long)e.sequence, (unsigned long long)e.timestamp, (unsigned long)dropped);
}

// Card ownership is exclusively on core 0. Never format a user's card.
// A batch leaves the queue only after a successful write AND SdFat sync.
class CardLog {
#if UPSTATION_HAS_SD
    SdFs card_;
    FsFile file_;
    enum State { WAITING, READY, FAULT, STOPPED } state_ = WAITING;
    uint64_t previous_ = 0;
    char filename_[16]{};
    char data_[4096]{};
    bool open(RuntimeState& state) {
        if (state_ == READY) return true;
        if (state_ != WAITING) return false;
        if (state.getXboxSdaPin() == 8 || state.getXboxSclPin() == 9) {
            state_ = FAULT; return false;
        }
        SPI1.setRX(8); SPI1.setCS(9); SPI1.setSCK(10); SPI1.setTX(11);
        if (!card_.begin(SdSpiConfig(9, DEDICATED_SPI, SD_SCK_MHZ(12), &SPI1))) {
            state_ = FAULT; return false;
        }
        for (unsigned i=1; i<=9999; ++i) {
            snprintf(filename_, sizeof(filename_), "POST%04u.TXT", i);
            if (!card_.exists(filename_)) {
                file_ = card_.open(filename_, O_WRONLY | O_CREAT | O_EXCL);
                if (file_) { state_ = READY; return true; }
                break;
            }
        }
        state_ = FAULT; return false;
    }
    void fail() { file_.close(); state_ = FAULT; }
#endif
public:
    const char* status() const {
#if UPSTATION_HAS_SD
        switch(state_) { case WAITING: return "waiting"; case READY: return "ready"; case FAULT: return "fault"; case STOPPED: return "stopped"; }
#endif
        return "disabled";
    }
    bool store(RuntimeState& state, bool preview) {
#if UPSTATION_HAS_SD
        SegmentData e{};
        if (!state.peekPostCode(0, e) || !open(state)) return false;
        size_t used = 0;
        uint32_t count = 0;
        uint64_t prev = previous_;
        for (; count < 32 && state.peekPostCode(count, e); ++count) {
            int n = formatPostLine(data_ + used, sizeof(data_) - used, e, prev, state.droppedPostCodes());
            if (n < 0 || (size_t)n >= sizeof(data_) - used) break;
            used += (size_t)n; prev = e.timestamp;
        }
        if (!count) return false;
        if (file_.write((const uint8_t*)data_, used) != used || !file_.sync()) { fail(); return false; }
        for (uint32_t i=0; i<count; ++i) state.popPostCode(&e);
        previous_ = prev;
        if (preview && Serial) Serial.write((const uint8_t*)data_, used);
        return true;
#else
        (void)state; (void)preview; return false;
#endif
    }
    void stop() {
#if UPSTATION_HAS_SD
        if (file_) { file_.sync(); file_.close(); }
        state_ = STOPPED;
#endif
    }
};

class UpstationMonitor {
    RuntimeState& state_;
    CardLog card_;
    AckWindow window_;
    enum Mode { WAIT, LIVE, SAVE } mode_ = WAIT;
    bool usb_ = false, hostSeen_ = false;
    uint32_t connectedAt_ = 0, lastReport_ = 0, heartbeat_ = 0, lastAck_ = 0, lastDisplay_ = 0;
    uint64_t previous_ = 0;
    char command_[64]{};
    size_t length_ = 0;
    const char* modeName() const { return mode_ == SAVE ? "pc" : mode_ == LIVE ? "live" : "wait"; }
    void setMode(Mode m) {
        if (mode_ != m) { mode_ = m; window_.reset(); previous_ = 0; lastAck_ = millis(); }
    }
    bool emit(const SegmentData& e) {
        char line[128];
        const int n = formatPostLine(line, sizeof(line), e, previous_, state_.droppedPostCodes());
        if (n < 0 || n >= (int)sizeof(line) || !Serial) return false;
        if (Serial.write((const uint8_t*)line, (size_t)n) != (size_t)n) {
            Serial.println(); return false;
        }
        previous_ = e.timestamp;
        if ((uint32_t)(millis() - lastDisplay_) >= 100) {
            state_.display()->printCode(e.code, getStringForCodeFlavor(e.flavor));
            lastDisplay_ = millis();
        }
        return true;
    }
    void execute() {
        if (!strcmp(command_, "@UP1 SAVE")) {
            hostSeen_ = true; heartbeat_ = millis(); setMode(SAVE);
        } else if (!strcmp(command_, "@UP1 LIVE")) {
            hostSeen_ = true; heartbeat_ = millis(); setMode(LIVE);
        } else if (!strncmp(command_, "@UP1 ACK ", 9) && mode_ == SAVE) {
            char* end = nullptr;
            if (command_[9] < '0' || command_[9] > '9') return;
            unsigned long n = strtoul(command_ + 9, &end, 10);
            if (end && !*end && n <= UINT32_MAX && window_.acknowledge<SegmentData>(
                (uint32_t)n, [this](uint32_t i, SegmentData& e){return state_.peekPostCode(i,e);},
                [this](SegmentData& e){return state_.popPostCode(&e);})) lastAck_ = millis();
        } else if (!strcmp(command_, "@UP1 SDSTOP")) {
            card_.stop();
            Serial.println("#UP1 SD stopped; power off before removing card");
        }
    }
public:
    explicit UpstationMonitor(RuntimeState& state) : state_(state) {}
    void resetLink() { usb_ = false; hostSeen_ = false; setMode(WAIT); window_.reset(); previous_ = 0; length_ = 0; }
    void resetTime() { previous_ = 0; }
    // Return false for legacy single-character commands (Ctrl-C, r, l).
    bool consume(int ch) {
        if (ch == CTRL_C) { resetLink(); return false; }
        if (ch == '@') { length_ = 1; command_[0] = '@'; return true; }
        if (!length_) return false;
        if (ch == '\n' || ch == '\r') {
            command_[length_] = 0; execute(); length_ = 0; return true;
        }
        if (length_ < sizeof(command_) - 1) command_[length_++] = (char)ch;
        else length_ = 0;
        return true;
    }
    void tick() {
        const uint32_t now = millis();
        const bool connected = (bool)Serial;
        if (!connected && usb_) resetLink();
        if (connected && !usb_) {
            usb_ = true; connectedAt_ = now; lastReport_ = now - 1000;
        }
        if (mode_ != WAIT && (!connected || (uint32_t)(now - heartbeat_) > 4000 ||
                (mode_ == SAVE && window_.sent() && (uint32_t)(now - lastAck_) > 8000))) {
            setMode(WAIT);
        }
        if (connected && (uint32_t)(now - lastReport_) >= 1000) {
            Serial.printf("#UP1 READY mode=%s dropped=%lu sd=%s\r\n", modeName(),
                (unsigned long)state_.droppedPostCodes(), card_.status());
            lastReport_ = now;
        }
        SegmentData event{};
        if (mode_ == SAVE && connected) {
            // Send a bounded prefix; the PC must ACK data committed to disk.
            for (unsigned i=0; i<32 && window_.sent()<1024; ++i) {
                if (!state_.peekPostCode(window_.sent(), event)) break;
                if (!emit(event)) break;
                if (!window_.sent()) lastAck_ = millis();
                window_.markSent();
            }
            return;
        }
        // A new connection gets a grace period to negotiate UP1 before legacy output.
        if (connected && !hostSeen_ && (uint32_t)(now - connectedAt_) < 2500) return;
        const bool live = connected && (mode_ == LIVE || !hostSeen_);
        if (card_.store(state_, live)) return;
        // In explicit live/legacy mode, no persistent sink is promised.
        // After a negotiated SAVE timeout, retain in RAM rather than silently discard.
        if (live) {
            for (unsigned i=0; i<32 && state_.peekPostCode(0,event); ++i) {
                if (!emit(event)) break;
                state_.popPostCode(&event);
            }
        }
    }
};
