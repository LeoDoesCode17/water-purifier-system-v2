#pragma once
#include <Arduino.h>
#include "core/type.h" // StateMachine enum

namespace state_manager
{
    StateMachine get_state_machine();
    void set_state_machine(StateMachine state_machine); // Changes the state and records when it was entered

    void start_process(); // IDLE -> RAW_SAMPLING (ignored if not IDLE). Called by the Start button

    uint32_t get_state_elapsed_ms();  // Time since the current state was entered
    uint32_t get_state_duration_ms(); // Planned length of the current state (0 for IDLE)

    uint32_t get_dosing_seconds();             // n: valve open time computed in MEASURING
    void set_dosing_seconds(uint32_t seconds); // Call this from MEASURING once n is known
}