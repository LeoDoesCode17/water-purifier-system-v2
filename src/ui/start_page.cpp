#include "start_page.h"
#include "lcd_utils.h"
#include "page_id.h"
#include "core/type.h"
#include "managers/page_manager.h"
#include "managers/state_manager.h"
#include "managers/sensor_manager.h"
#include "managers/actuator_manager.h"

namespace pages
{
    StartPage start_page;

    namespace
    {
        constexpr int LCD_COLS = lcd_utils::COLS;
        constexpr int LCD_ROWS = 4;
        constexpr unsigned long REFRESH_INTERVAL_MS = 200; // How often the display is rebuilt

        // The two selectable entries in IDLE
        constexpr int ITEM_START = 0;
        constexpr int ITEM_BACK = 1;
        constexpr int IDLE_ITEM_COUNT = 2;

        const PageId BACK_TARGET = PageId::Menu;

        // What is currently drawn on each row. Rows are rebuilt every refresh, but only the
        // rows whose text changed are sent to the LCD, so there is no flicker and little I2C traffic.
        String shown_rows[LCD_ROWS];
        bool shown_valid = false; // false = nothing drawn yet, draw every row
        unsigned long last_refresh_ms = 0;

        // ---- Text helpers -------------------------------------------------------

        // `left` at the start of the row and `right` at the end, with at least one space between.
        String alignRight(const String &left, const String &right)
        {
            String row = left;
            row += ' ';
            while (static_cast<int>(row.length()) < LCD_COLS - static_cast<int>(right.length()))
            {
                row += ' ';
            }
            row += right;
            return row;
        }

        // Elapsed / total time of the current state, from state_manager
        void stateTiming(uint32_t &elapsed_ms, uint32_t &duration_ms)
        {
            elapsed_ms = state_manager::get_state_elapsed_ms();
            duration_ms = state_manager::get_state_duration_ms();
        }

        // Header row (row 0): state name on the left, remaining time on the right.
        // States of a minute or longer show "mm:ss" (e.g. 29:59), shorter ones show "3s".
        String headerRow(const char *name)
        {
            uint32_t elapsed, duration;
            stateTiming(elapsed, duration);

            const uint32_t remaining_ms = (elapsed < duration) ? (duration - elapsed) : 0;
            const unsigned long remaining_s = (remaining_ms + 999) / 1000; // Round up: 5s, 4s ... 1s, 0s

            String time;
            if (duration >= 60000)
            {
                char buffer[8];
                snprintf(buffer, sizeof(buffer), "%lu:%02lu", remaining_s / 60, remaining_s % 60);
                time = buffer;
            }
            else
            {
                time = String(remaining_s) + "s";
            }
            return alignRight(name, time);
        }

        // Progress bar for the current state, e.g. "[=======           ]" (always 20 characters)
        String progressRow()
        {
            uint32_t elapsed, duration;
            stateTiming(elapsed, duration);

            float fraction = (duration > 0) ? static_cast<float>(elapsed) / duration : 0.0f;
            if (fraction > 1.0f)
            {
                fraction = 1.0f;
            }

            const int inner = LCD_COLS - 2; // Space between "[" and "]"
            const int filled = static_cast<int>(fraction * inner + 0.5f);

            String bar = "[";
            for (int i = 0; i < inner; i++)
            {
                bar += (i < filled) ? '=' : ' ';
            }
            bar += ']';
            return bar;
        }

        // ---- One builder per state: fills rows[0..3] with the text for that state ----

        void buildIdle(String rows[], int selected)
        {
            rows[0] = "START";
            rows[1] = "Ready to purify";
            rows[2] = String(selected == ITEM_START ? "> " : "  ") + "Start";
            rows[3] = String(selected == ITEM_BACK ? "> " : "  ") + "Back";
        }

        void buildRawSampling(String rows[])
        {
            rows[0] = headerRow("RAW SAMPLING");
            rows[1] = "Reading sensors...";
            rows[2] = progressRow();
            rows[3] = "> Back";
        }

        void buildMeasuring(String rows[])
        {
            rows[0] = headerRow("MEASURING");
            rows[1] = "Computing dose...";
            rows[2] = progressRow();
            rows[3] = "> Back";
        }

        void buildDosing(String rows[])
        {
            const bool valve_open = actuator_manager::is_actuator_on(Actuator::VALVE);
            const String n = "n=" + String(state_manager::get_dosing_seconds()) + "s";

            rows[0] = headerRow("DOSING");
            rows[1] = alignRight(String("Valve: ") + (valve_open ? "OPEN" : "CLOSED"), n);
            rows[2] = progressRow();
            rows[3] = "> Back";
        }

        // Live sensor readings. The title row is added by the caller; this fills rows 1-3.
        //   pH 2.51V     TDS 1.05V
        //   Turb 0.87V   Tmp 27.3C
        //   Dist 23.4cm     > Back
        void fillSensorRows(String rows[])
        {
            const uart_sensor_t data = sensor_manager::get_uart_sensor_data();

            rows[1] = alignRight("pH " + String(data.ph_voltage, 2) + "V",
                                 "TDS " + String(data.tds_voltage, 2) + "V");
            rows[2] = alignRight("Turb " + String(data.turbidity_voltage, 2) + "V",
                                 "Tmp " + String(data.temperature_celcius, 1) + "C");
            rows[3] = alignRight("Dist " + String(data.distance_cm, 1) + "cm", "> Back");
        }

        void buildMixing(String rows[])
        {
            rows[0] = headerRow("MIXING");
            fillSensorRows(rows);
        }

        void buildSettling(String rows[])
        {
            rows[0] = headerRow("SETTLING");
            fillSensorRows(rows);
        }

        void buildFinalSampling(String rows[])
        {
            rows[0] = headerRow("FINAL SAMPLING");
            fillSensorRows(rows);
        }

        void buildCompleted(String rows[])
        {
            rows[0] = headerRow("COMPLETED");
            rows[1] = "Purification done!";
            rows[2] = "";
            rows[3] = "> Back";
        }

        void buildFailed(String rows[])
        {
            rows[0] = headerRow("FAILED");
            rows[1] = "Process failed!";
            rows[2] = "Check the system";
            rows[3] = "> Back";
        }

        // Sends only the rows that changed since the last draw
        void drawRows(LiquidCrystal_I2C &lcd, const String rows[])
        {
            for (int row = 0; row < LCD_ROWS; row++)
            {
                if (!shown_valid || rows[row] != shown_rows[row])
                {
                    lcd_utils::printLine(lcd, row, rows[row]);
                    shown_rows[row] = rows[row];
                }
            }
            shown_valid = true;
        }
    }

    void StartPage::onEnter(LiquidCrystal_I2C &lcd)
    {
        lcd.clear();
        lcd.backlight();

        selected_ = ITEM_START; // Cursor starts on "Start" (only matters in IDLE)
        shown_valid = false;    // Force a full redraw on the first update()
        last_refresh_ms = 0;    // ...which happens immediately
    }

    void StartPage::onExit() {}

    void StartPage::update(LiquidCrystal_I2C &lcd, long encoderDelta, bool buttonPressed)
    {
        // Read the state on every call (the old file read it once at startup)
        const StateMachine state = state_manager::get_state_machine();
        bool force_refresh = false; // true after input, so the screen reacts immediately

        // ---- Input -------------------------------------------------------------
        if (buttonPressed)
        {
            if (state == StateMachine::IDLE && selected_ == ITEM_START)
            {
                state_manager::start_process(); // IDLE -> RAW_SAMPLING; the next refresh shows it
                force_refresh = true;
            }
            else
            {
                // "Back" in IDLE, or the "> Back" row shown in every other state.
                // The process keeps running in state_manager; coming back shows its current state.
                page_manager::navigate_to(BACK_TARGET);
                return;
            }
        }

        if (encoderDelta != 0 && state == StateMachine::IDLE) // Only IDLE has a choice to scroll through
        {
            const int step = static_cast<int>(encoderDelta % IDLE_ITEM_COUNT);
            selected_ = (selected_ + step + IDLE_ITEM_COUNT) % IDLE_ITEM_COUNT;
            force_refresh = true;
        }

        // ---- Display -------------------------------------------------------------
        // Rebuild at a fixed rate (timers, progress bars and sensor values keep changing)
        if (!force_refresh && millis() - last_refresh_ms < REFRESH_INTERVAL_MS)
        {
            return;
        }
        last_refresh_ms = millis();

        String rows[LCD_ROWS];

        switch (state_manager::get_state_machine())
        {
        case StateMachine::IDLE:
            buildIdle(rows, selected_);
            break;
        case StateMachine::RAW_SAMPLING:
            buildRawSampling(rows);
            break;
        case StateMachine::MEASURING:
            buildMeasuring(rows);
            break;
        case StateMachine::DOSING:
            buildDosing(rows);
            break;
        case StateMachine::MIXING:
            buildMixing(rows);
            break;
        case StateMachine::SETTLING:
            buildSettling(rows);
            break;
        case StateMachine::FINAL_SAMPLING:
            buildFinalSampling(rows);
            break;
        case StateMachine::COMPLETED:
            buildCompleted(rows);
            break;
        case StateMachine::FAILED:
            buildFailed(rows);
            break;
        default:
            rows[0] = "UNKNOWN STATE";
            rows[3] = "> Back";
            break;
        }

        drawRows(lcd, rows);
    }
}