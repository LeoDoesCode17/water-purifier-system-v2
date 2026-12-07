#include "state_manager.h"

namespace
{
    // volatile: the UI task reads these while other tasks may write them
    volatile StateMachine state = StateMachine::IDLE;
    volatile uint32_t state_entered_ms = 0; // Set with millis() every time the state changes
    volatile uint32_t dosing_seconds = 0;   // Computed in MEASURING

    uint32_t duration_ms_for(StateMachine s)
    {
        switch (s)
        {
        case StateMachine::RAW_SAMPLING:
            return 5000UL;
        case StateMachine::MEASURING:
            return 5000UL;
        case StateMachine::DOSING:
            return (dosing_seconds + 2) * 1000UL; // n + 2 seconds
        case StateMachine::MIXING:
            return 30UL * 60UL * 1000UL; // 30 minutes
        case StateMachine::SETTLING:
            return 60UL * 60UL * 1000UL; // 1 hour
        case StateMachine::FINAL_SAMPLING:
            return 5000UL;
        case StateMachine::COMPLETED:
            return 5000UL;
        case StateMachine::FAILED:
            return 5000UL;
        default:
            return 0; // IDLE has no duration
        }
    }
}

namespace state_manager
{
    void set_state_machine(StateMachine state_machine)
    {
        if (state_machine == state) // Same state again: keep the original entry time
        {
            return;
        }
        // Timestamp first, then the state: a reader on another task can then never see
        // the new state with the old timestamp (worst case: one slightly-off 200 ms frame).
        state_entered_ms = millis();
        state = state_machine;
    }

    StateMachine get_state_machine()
    {
        return state;
    }

    void start_process()
    {
        if (state == StateMachine::IDLE) // Ignore the call while a process is already running
        {
            set_state_machine(StateMachine::RAW_SAMPLING);
        }
    }

    uint32_t get_state_elapsed_ms()
    {
        return millis() - state_entered_ms; // Unsigned subtraction stays correct across millis() overflow
    }

    uint32_t get_state_duration_ms()
    {
        return duration_ms_for(state);
    }

    uint32_t get_dosing_seconds()
    {
        return dosing_seconds;
    }

    void set_dosing_seconds(uint32_t seconds)
    {
        dosing_seconds = seconds;
    }
}