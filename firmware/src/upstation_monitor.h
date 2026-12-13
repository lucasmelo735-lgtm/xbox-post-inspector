#pragma once
#include <Arduino.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "common.h"
#include "wire_protocol.h"
#include "sd_protocol.h"
#include <cstdarg>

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

inline int formatPostLine(char* out, size_t len, const SegmentData& e, uint64_t previous, uint32_t dropped, uint64_t boot) {
    const uint64_t delta = previous && e.timestamp >= previous ? e.timestamp - previous : 0;
    return upFormat(out,len,getStringForCodeFlavor(e.flavor),e.code,delta,e.timestamp,e.sequence,dropped,boot);
}
inline uint64_t createBootId() {
#if defined(ARDUINO_ARCH_RP2040)
    return ((uint64_t)rp2040.hwrand32()<<32) | rp2040.hwrand32();
#else
    return now_us64(); // Non-RP2040 builds not supported by this project.
#endif
}

// Card ownership is exclusively on core 0. Never format a user's card.
// A batch leaves the queue only after a successful write AND SdFat sync.
class CardLog {
    // SD replies share the CDC wire, but are never POST frames.
#if UPSTATION_HAS_SD
    char response_[2400]{};
#else
    char response_[128]{};
#endif
    void reply(const char* id,const char* fmt,...) {
        int n=snprintf(response_,sizeof(response_),"#UPSD %s ",id);
        if(n<0||(size_t)n>=sizeof(response_))return;
        va_list ap;va_start(ap,fmt);
        int m=vsnprintf(response_+n,sizeof(response_)-(size_t)n,fmt,ap);va_end(ap);
        if(m<0||(size_t)m>=sizeof(response_)-(size_t)n)return;
        int size=sdFinish(response_,sizeof(response_),(size_t)n+(size_t)m);
        if(size>0 && Serial)Serial.write((const uint8_t*)response_,(size_t)size);
    }
#if UPSTATION_HAS_SD
    SdFs card_;
    FsFile file_;
    enum State { WAITING, READY, FAULT, STOPPED } state_ = WAITING;
    uint64_t previous_ = 0;
    char filename_[16]{};
    char data_[4096]{};
    unsigned nextFile_=1;
    uint8_t readBuffer_[1024]{};
    char hexBuffer_[2049]{};
    bool mount(RuntimeState& state) {
        if (state_ == READY) return true;
        if (state_ != WAITING) return false;
        if (state.getXboxSdaPin() == 8 || state.getXboxSclPin() == 9) {
            state_ = FAULT; return false;
        }
        SPI1.setRX(8); SPI1.setCS(9); SPI1.setSCK(10); SPI1.setTX(11);
        if (!card_.begin(SdSpiConfig(9, DEDICATED_SPI, SD_SCK_MHZ(12), &SPI1))) {
            state_ = FAULT; return false;
        }
        state_=READY;return true;
    }
    bool open(RuntimeState& state) {
        if(!mount(state))return false;
        if(file_)return true;
        for (; nextFile_<=9999; ++nextFile_) {
            snprintf(filename_, sizeof(filename_), "POST%04u.TXT", nextFile_);
            if (!card_.exists(filename_)) {
                file_ = card_.open(filename_, O_WRONLY | O_CREAT | O_EXCL);
                if (file_) { ++nextFile_;previous_=0;return true; }
                break;
            }
        }
        filename_[0]=0;state_=FAULT;return false;
    }
    void fail() { file_.close();filename_[0]=0;state_=FAULT; }
    bool active(const char* name) const { return file_ && !strcmp(name,filename_); }
    bool seal() {
        if(!file_)return true;
        if(!file_.sync()||!file_.close()){fail();return false;}
        filename_[0]=0;previous_=0;return true;
    }
    void list(const char* id,uint64_t cursor) {
        // Page directory entries instead of emitting an unbounded listing.
        FsFile root=card_.open("/",O_RDONLY),entry;
        if(!root||!root.isDir()){reply(id,"ERR DIR");return;}
        char items[896]{};size_t used=0;unsigned skipped=0,count=0;
        while(entry.openNext(&root,O_RDONLY)){
            char name[32]{};
            const bool valid=entry.isFile()&&entry.getName(name,sizeof(name))&&sdLogName(name);
            if(valid){
                if(skipped<cursor)++skipped;
                else{
                    int n=snprintf(items+used,sizeof(items)-used," %s,%llu,%u",name,
                        (unsigned long long)entry.fileSize(),active(name)?1u:0u);
                    if(n<0||(size_t)n>=sizeof(items)-used){entry.close();root.close();reply(id,"ERR LIST");return;}
                    used+=(size_t)n;++count;
                }
            }
            entry.close();
            if(count>=16)break;
        }
        const bool bad=root.getError()!=0;root.close();
        if(bad){reply(id,"ERR DIR");return;}
        if(count==16 && cursor+count<9999)reply(id,"LIST %llu%s",(unsigned long long)(cursor+count),items);
        else reply(id,"LIST -%s",items);
    }
    void readChunk(const char* id,const char* name,uint64_t offset,uint64_t expected) {
        // Seal the currently written file before opening it for reading.
        // Subsequent POST events are written to a new file.
        if(active(name)){
            if(offset!=0){reply(id,"ERR ACTIVE");return;}
            if(!seal()){reply(id,"ERR SYNC");return;}
        }
        FsFile in=card_.open(name,O_RDONLY);
        if(!in||!in.isFile()){in.close();reply(id,"ERR NOTFOUND");return;}
        const uint64_t size=in.fileSize();
        // Read exactly the listed snapshot; a changed file requires refresh.
        if(size!=expected||offset>size){in.close();reply(id,"ERR CHANGED");return;}
        const size_t want=(size-offset)>sizeof(readBuffer_)?sizeof(readBuffer_):(size_t)(size-offset);
        if(want && (!in.seekSet(offset)||in.read(readBuffer_,want)!=(int)want)){in.close();reply(id,"ERR READ");return;}
        if(!in.close()){reply(id,"ERR READ");return;}
        if(sdHex(hexBuffer_,sizeof(hexBuffer_),readBuffer_,want)<0){reply(id,"ERR ENCODE");return;}
        reply(id,"DATA %s %llu %llu %s",name,(unsigned long long)offset,(unsigned long long)size,want?hexBuffer_:"-");
    }
    void erase(const char* id,const char* name,uint64_t expected) {
        if(active(name)){reply(id,"ERR ACTIVE");return;}
        FsFile in=card_.open(name,O_RDONLY);
        if(!in||!in.isFile()){in.close();reply(id,"ERR NOTFOUND");return;}
        const bool same=in.fileSize()==expected;
        if(!in.close()){reply(id,"ERR READ");return;}
        if(!same){reply(id,"ERR CHANGED");return;}
        if(!card_.remove(name)){reply(id,"ERR DELETE");return;}
        reply(id,"DELETED %s",name);
    }
#endif
public:
    const char* status() const {
#if UPSTATION_HAS_SD
        switch(state_) { case WAITING: return "waiting"; case READY: return "ready"; case FAULT: return "fault"; case STOPPED: return "stopped"; }
#endif
        return "disabled";
    }
    bool store(RuntimeState& state, bool preview, uint64_t boot) {
#if UPSTATION_HAS_SD
        SegmentData e{};
        if (!state.peekPostCode(0, e) || !open(state)) return false;
        size_t used = 0;
        uint32_t count = 0;
        uint64_t prev = previous_;
        for (; count < 32 && state.peekPostCode(count, e); ++count) {
            int n = formatPostLine(data_ + used, sizeof(data_) - used, e, prev, state.droppedPostCodes(), boot);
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
        (void)state; (void)preview; (void)boot; return false;
#endif
    }
    // The only filesystem owner is core 0; each operation is bounded to
    // one request/chunk. Heartbeat and capture run between requests.
    void manage(RuntimeState& state,const char* id,char* args) {
#if UPSTATION_HAS_SD
        if(!mount(state)){reply(id,"ERR CARD");return;}
        char* rest=nullptr;
        char* action=strtok_r(args," ",&rest);
        if(!action){reply(id,"ERR COMMAND");return;}
        if(!strcmp(action,"INFO")&&!strtok_r(nullptr," ",&rest)){
            const uint64_t unit=card_.vol()->bytesPerCluster();
            const uint64_t total=(uint64_t)card_.vol()->clusterCount()*unit;
            const int32_t free=card_.vol()->freeClusterCount();
            char available[24];
            if(free<0)strcpy(available,"-");
            else snprintf(available,sizeof(available),"%llu",(unsigned long long)((uint64_t)free*unit));
            reply(id,"INFO %llu %s %s",(unsigned long long)total,available,file_?filename_:"-");
        }else if(!strcmp(action,"LIST")){
            uint64_t cursor=0;
            if(!sdUint(strtok_r(nullptr," ",&rest),cursor)||cursor>9999||strtok_r(nullptr," ",&rest)){reply(id,"ERR COMMAND");return;}
            list(id,cursor);
        }else if(!strcmp(action,"READ")){
            const char* name=strtok_r(nullptr," ",&rest);uint64_t offset=0,size=0;
            if(!sdLogName(name)||!sdUint(strtok_r(nullptr," ",&rest),offset)||!sdUint(strtok_r(nullptr," ",&rest),size)||strtok_r(nullptr," ",&rest)){reply(id,"ERR COMMAND");return;}
            readChunk(id,name,offset,size);
        }else if(!strcmp(action,"DELETE")){
            const char* name=strtok_r(nullptr," ",&rest);uint64_t size=0;
            if(!sdLogName(name)||!sdUint(strtok_r(nullptr," ",&rest),size)||strtok_r(nullptr," ",&rest)){reply(id,"ERR COMMAND");return;}
            erase(id,name,size);
        }else reply(id,"ERR COMMAND");
#else
        (void)state;(void)args;reply(id,"ERR UNSUPPORTED");
#endif
    }
    void stop() {
#if UPSTATION_HAS_SD
        if(!seal())return;
        state_ = STOPPED;
#endif
    }
};

class UpstationMonitor {
    RuntimeState& state_;
    CardLog card_;
    AckWindow window_;
    enum Mode { WAIT, LIVE, SAVE } mode_ = WAIT;
    bool usb_ = false, hostSeen_ = false, backedOff_ = false;
    uint32_t backoffAt_ = 0;
    uint64_t boot_ = 0;
    uint32_t connectedAt_ = 0, lastReport_ = 0, heartbeat_ = 0, lastAck_ = 0, lastDisplay_ = 0;
    uint64_t previous_ = 0;
    char command_[96]{};
    bool discardCommand_ = false;
    size_t length_ = 0;
    const char* modeName() const { return mode_ == SAVE ? "pc" : mode_ == LIVE ? "live" : "wait"; }
    void setMode(Mode m) {
        if (mode_ != m) { mode_ = m; window_.reset(); previous_ = 0; lastAck_ = millis(); }
    }
    bool emit(const SegmentData& e) {
        char line[192];
        const int n = formatPostLine(line, sizeof(line), e, previous_, state_.droppedPostCodes(), boot_);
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
    bool matchesBoot(const char* value) const {
        char id[17];
        snprintf(id,sizeof(id),"%016llx",(unsigned long long)boot_);
        return !strncmp(value,id,16);
    }
    void execute() {
        const uint32_t now=millis();
        if (!strncmp(command_, "@UP1 SAVE ", 10) && strlen(command_+10)==16 && matchesBoot(command_+10)) {
            hostSeen_=true; heartbeat_=now;
            if(!backedOff_ || (uint32_t)(now-backoffAt_)>=2000) { backedOff_=false; setMode(SAVE); }
        } else if (!strncmp(command_, "@UP1 LIVE ", 10) && strlen(command_+10)==16 && matchesBoot(command_+10)) {
            hostSeen_=true; heartbeat_=now; setMode(LIVE);
        } else if (!strncmp(command_, "@UP1 ACK ", 9) && mode_==SAVE && strlen(command_)>26 &&
                   matchesBoot(command_+9) && command_[25]==' ') {
            const char* p=command_+26;
            if (*p<'0'||*p>'9')return;
            char* end=nullptr;
            unsigned long long n=strtoull(p,&end,10);
            SegmentData first{};
            // ACK is per-event, not cumulative: never discard an unconfirmed prefix.
            if(end && !*end && n<=UINT32_MAX && window_.sent() &&
               state_.peekPostCode(0,first) && first.sequence==(uint32_t)n &&
               window_.acknowledge<SegmentData>((uint32_t)n,
                 [this](uint32_t i, SegmentData& e){return state_.peekPostCode(i,e);},
                 [this](SegmentData& e){return state_.popPostCode(&e);})) lastAck_=now;
        } else if (!strncmp(command_,"@UP1 SD ",8)) {
            // Bind SD commands to this boot, and accept only a strict request ID.
            char* p=command_+8;
            if(strlen(p)<27||p[16]!=' '||p[25]!=' ')return;
            p[16]=0;p[25]=0;
            if(sdTokenHex(p,16)&&matchesBoot(p)&&sdTokenHex(p+17,8)){
                card_.manage(state_,p+17,p+26);
            }
        } else if (!strcmp(command_, "@UP1 SDSTOP")) {
            card_.stop();
            Serial.println("#UP1 SD stopped; power off before removing card");
        }
    }
public:
    explicit UpstationMonitor(RuntimeState& state) : state_(state) {}
    void begin() { boot_=createBootId(); if(!boot_)boot_=1; }
    void resetLink() { usb_ = false; setMode(WAIT); window_.reset(); previous_ = 0; length_ = 0; discardCommand_=false; }
    void resetTime() { previous_ = 0; }
    // Return false for legacy single-character commands (Ctrl-C, r, l).
    bool consume(int ch) {
        if (ch == CTRL_C) { resetLink(); return false; }
        if (ch == '@') { discardCommand_=false; length_ = 1; command_[0] = '@'; return true; }
        if(discardCommand_) { if(ch=='\n'||ch=='\r')discardCommand_=false; return true; }
        if (!length_) return false;
        if (ch == '\n' || ch == '\r') {
            command_[length_] = 0; execute(); length_ = 0; return true;
        }
        if (length_ < sizeof(command_) - 1) command_[length_++] = (char)ch;
        else { length_ = 0; discardCommand_=true; }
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
            if(mode_==SAVE){backedOff_=true;backoffAt_=now;}
            setMode(WAIT);
        }
        if (connected && (uint32_t)(now - lastReport_) >= 1000) {
            Serial.printf("#UP1 READY mode=%s dropped=%lu sd=%s boot=%016llx ack=exact sdmgr=%u\r\n", modeName(),
                (unsigned long)state_.droppedPostCodes(), card_.status(), (unsigned long long)boot_, (unsigned)UPSTATION_HAS_SD);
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
        if (card_.store(state_, live, boot_)) return;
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
