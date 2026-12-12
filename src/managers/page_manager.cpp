#include "page_manager.h"
#include "ui/i_page.h"
#include "sensor_manager.h"
#include "ui/landing_page.h"
#include "ui/menu_page.h"
#include "ui/network_configuration_page.h"
#include "ui/config_mode_page.h"
#include "ui/settings_page.h"
#include "ui/about_page.h"
#include "ui/networks_page.h"
#include "ui/test_sensors_page.h"
#include "ui/test_actuators_page.h"
#include "ui/start_page.h"
#include "ui/network_status_page.h"
#include "ui/ota_page.h" 
#include "ota_manager.h"

namespace
{
    LiquidCrystal_I2C *lcd_ptr = nullptr;
    pages::IPage *current_page = nullptr;
    long last_encoder_position = 0;

    pages::PageId current_id = pages::PageId::Landing;      // new: which page is showing right now
    pages::PageId page_before_ota = pages::PageId::Landing; // new: where to return if the update fails

    pages::IPage *page_for(pages::PageId id)
    {
        switch (id)
        {
        case pages::PageId::Landing:
            return &pages::landing_page;
        case pages::PageId::Menu:
            return &pages::menu_page;
        case pages::PageId::Settings:
            return &pages::settings_page;
        case pages::PageId::About:
            return &pages::about_page;
        case pages::PageId::NetworkConfig:
            return &pages::network_configuration_page;
        case pages::PageId::ConfigMode:
            return &pages::config_mode_page;
        case pages::PageId::Networks:
            return &pages::networks_page;
        case pages::PageId::TestSensors:
            return &pages::test_sensors_page;
        case pages::PageId::TestActuators:
            return &pages::test_actuators_page;
        case pages::PageId::Start:
            return &pages::start_page;
        case pages::PageId::NetworkStatus:
            return &pages::network_status_page;
        case pages::PageId::Ota: // new
            return &pages::ota_page;
        }
        return &pages::landing_page;
    }

    // new: shows the OTA page while a firmware update runs, and goes back if it fails.
    // Called from update(), i.e. from the main task, the only task that may touch the LCD.
    // (The OTA callbacks run in the OTA task, so they only set a state and never draw anything.)
    void handle_ota_display()
    {
        const ota_manager::OtaState ota = ota_manager::get_ota_state();

        if ((ota == ota_manager::OtaState::IN_PROGRESS || ota == ota_manager::OtaState::SUCCESS) &&
            current_id != pages::PageId::Ota)
        {
            page_before_ota = current_id; // Remember the page we are leaving
            page_manager::navigate_to(pages::PageId::Ota);
        }
        else if (ota == ota_manager::OtaState::FAILED && current_id == pages::PageId::Ota)
        {
            page_manager::navigate_to(page_before_ota); // Update failed: back to where we were
        }
    }
}

namespace page_manager
{
    void initialize(LiquidCrystal_I2C &lcd)
    {
        lcd_ptr = &lcd;
        navigate_to(pages::PageId::Landing);
    }

    void update()
    {
        if (current_page == nullptr || lcd_ptr == nullptr)
        {
            return;
        }

        handle_ota_display(); // new: may switch to / from the OTA page before the page below is updated

        const long position = sensor_manager::getEncoderPosition();
        const long delta = position - last_encoder_position;
        last_encoder_position = position;
        const bool button_pressed = sensor_manager::wasEncoderButtonPressed();
        current_page->update(*lcd_ptr, delta, button_pressed);
    }

    void navigate_to(pages::PageId id)
    {
        if (current_page != nullptr)
        {
            current_page->onExit();
        }

        sensor_manager::setEncoderPosition(0);
        last_encoder_position = 0;
        current_id = id; // new: keep track of which page is active
        current_page = page_for(id);
        current_page->onEnter(*lcd_ptr);
    }

} // namespace page_manager