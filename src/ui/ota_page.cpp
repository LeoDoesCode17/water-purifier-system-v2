#include "ota_page.h"
#include "lcd_utils.h"
#include "managers/ota_manager.h"

namespace pages
{
    OtaPage ota_page;

    namespace
    {
        constexpr int LCD_ROWS = 4;
        constexpr unsigned long REDRAW_INTERVAL_MS = 100; // Redraw up to 10 times per second

        // Progress bar like "[=========         ]" (always 20 characters)
        String progressBar(uint8_t percent)
        {
            const int inner = lcd_utils::COLS - 2;           // Space between "[" and "]"
            const int filled = (percent * inner + 50) / 100; // Rounded

            String bar = "[";
            for (int i = 0; i < inner; i++)
            {
                bar += (i < filled) ? '=' : ' ';
            }
            bar += ']';
            return bar;
        }
    }

    void OtaPage::onEnter(LiquidCrystal_I2C &lcd)
    {
        lcd.clear();
        lcd.backlight();
        shownValid_ = false; // Force a full draw
        lastDrawMs_ = 0;     // ...on the first update()
    }

    void OtaPage::onExit() {}

    void OtaPage::update(LiquidCrystal_I2C &lcd, long encoderDelta, bool buttonPressed)
    {
        // Input is ignored on purpose: a running update can't be cancelled from the UI.

        if (millis() - lastDrawMs_ < REDRAW_INTERVAL_MS)
        {
            return;
        }
        lastDrawMs_ = millis();

        const ota_manager::OtaState state = ota_manager::get_ota_state();
        const uint8_t percent = ota_manager::get_ota_progress();

        String rows[LCD_ROWS];
        rows[0] = "FIRMWARE UPDATE";

        if (state == ota_manager::OtaState::SUCCESS)
        {
            rows[1] = "Update complete!";
            rows[2] = progressBar(100);
            rows[3] = "Rebooting...";
        }
        else if (state == ota_manager::OtaState::FAILED) // new
        {
            rows[1] = "Update failed!";
            rows[2] = "Please try again";
            rows[3] = "Returning...";
        }
        else
        {
            rows[1] = "Do not power off!";
            rows[2] = progressBar(percent);
            rows[3] = "Progress: " + String(percent) + "%";
        }

        // Send only the rows that changed since the last draw
        for (int row = 0; row < LCD_ROWS; row++)
        {
            if (!shownValid_ || rows[row] != shown_[row])
            {
                lcd_utils::printLine(lcd, row, rows[row]);
                shown_[row] = rows[row];
            }
        }
        shownValid_ = true;
    }
}