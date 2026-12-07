#pragma once
#include "i_page.h"

namespace pages
{
    class StartPage : public IPage
    {
    public:
        void onEnter(LiquidCrystal_I2C &lcd) override;
        void onExit() override;
        void update(LiquidCrystal_I2C &lcd, long encoderDelta, bool buttonPressed) override;

    private:
        int selected_ = 0; // Only used in IDLE: 0 = Start, 1 = Back
    };

    extern StartPage start_page;
}