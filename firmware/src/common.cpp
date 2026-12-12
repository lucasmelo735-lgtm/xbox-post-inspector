#include "common.h"

RuntimeState::RuntimeState(Display display) :
    _display(display)
{}

bool RuntimeState::begin() {
    initialized = _display.begin();
    return initialized;
}