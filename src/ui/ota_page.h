#pragma once
#include <Arduino.h>
#include "i_page.h"

namespace pages
{
    class OtaPage : public IPage
    {
    public:
        void onEnter(LiquidCrystal_I2C &lcd) override;
        void onExit() override;
        void update(LiquidCrystal_I2C &lcd, long encoderDelta, bool buttonPressed) override;

    private:
        String shown_[4];         // Text currently drawn on each row
        bool shownValid_ = false; // false = nothing drawn yet, draw every row
        unsigned long lastDrawMs_ = 0;
    };

    extern OtaPage ota_page;
}