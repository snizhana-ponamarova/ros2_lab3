#pragma once
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <stdexcept>

// Спільна модель кімнати для обох способів координації.
struct HotelRoom {
    bool pillows = false;
    bool sheets = false;
    int required_attempts = 2;
    int attempts = 0;
    std::string season = "winter";
    bool clean = false;
    bool linen_changed = false;
    std::string blanket;

    static HotelRoom from_env() {
        HotelRoom room;
        if (const char* s = std::getenv("HOTEL_SEASON")) room.season = s;
        if (room.season != "winter" && room.season != "summer" &&
            room.season != "spring" && room.season != "autumn")
            throw std::invalid_argument("HOTEL_SEASON: winter/spring/summer/autumn");
        if (const char* s = std::getenv("HOTEL_CLEAN_ATTEMPTS")) {
            room.required_attempts = std::stoi(s);
            if (room.required_attempts < 0 || room.required_attempts > 4)
                throw std::invalid_argument("HOTEL_CLEAN_ATTEMPTS: 0..4");
        }
        if (const char* s = std::getenv("HOTEL_SUPPLIES")) {
            room.pillows = room.sheets = (std::string(s) == "1");
        }
        room.clean = room.required_attempts == 0;
        return room;
    }
    bool check_supplies() const {
        std::cout << "Pillows: " << (pillows ? "available" : "missing")
                  << "; Sheets: " << (sheets ? "available" : "missing") << std::endl;
        return pillows && sheets;
    }
    void fetch_supplies() {
        pillows = sheets = true;
        std::cout << "Missing supplies replenished" << std::endl;
    }
    bool check_clean() const {
        std::cout << "Bed: " << (clean ? "clean" : "stained") << std::endl;
        return clean;
    }
    bool clean_once() {
        if (clean) return true;
        if (attempts >= 3) return false;
        ++attempts;
        clean = attempts >= required_attempts;
        std::cout << "Cleaning attempt " << attempts << "/3: "
                  << (clean ? "success" : "stains remain") << std::endl;
        return clean;
    }
    void change_linen() {
        linen_changed = true;
        std::cout << "Bed linen replaced" << std::endl;
    }
    void change_blanket() {
        blanket = season == "winter" ? "warm" : season == "summer" ? "light" : "medium";
        std::cout << "Season: " << season << "; blanket: " << blanket << std::endl;
    }
    void finish(bool ok) const {
        std::cout << "RESULT: " << (ok ? "SUCCESS - room ready" : "FAILURE - manual cleaning required")
                  << "; attempts=" << attempts << std::endl;
    }
};
