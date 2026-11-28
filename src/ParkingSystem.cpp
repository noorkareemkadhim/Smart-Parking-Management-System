#include "ParkingSystem.h"
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
    
bool validPlate(const std::string& plate) {
    return !plate.empty()
        && plate.size() <= 20
        && plate.find_first_of("\r\n\t") == std::string::npos
        && plate.find_first_not_of(' ') != std::string::npos;
}
}

double HourlyPricing::calculate(int hours) const {
    if (hours <= 0) throw std::invalid_argument("Hours must be positive");
    return rate_ * hours;
}

double FlatRatePricing::calculate(int hours) const {
    if (hours <= 0)
        throw std::invalid_argument("Hours must be positive");
    return fee_;
}

ParkingSystem::ParkingSystem(int capacity) {
    if (capacity <= 0) throw std::invalid_argument("Capacity must be positive");
    for (int i = 1; i <= capacity; ++i) spots_.push_back({i, ""});
}

bool ParkingSystem::park(const std::string& plate) {
    if (!validPlate(plate)) return false;
    for (const auto& spot : spots_) if (spot.plate == plate) return false;
    for (auto& spot : spots_) {
        if (!spot.occupied()) {
    spot.plate = plate;
    spot.entryTime = std::time(nullptr);
    return true;
}
    }
    return false;
}

bool ParkingSystem::remove(const std::string& plate) {
    for (auto& spot : spots_) {
        if (spot.plate == plate && spot.occupied()) {
    spot.plate.clear();
    spot.entryTime = 0;
    return true;
}
    }
    return false;
}
int ParkingSystem::findCar(const std::string& plate) const {
    for (const auto& spot : spots_) {
        if (spot.plate == plate && spot.occupied()) {
            return spot.number;
        }
    }
    return -1;
}
int ParkingSystem::parkingHours(const std::string& plate) const {
    for (const auto& spot : spots_) {
        if (spot.plate == plate && spot.occupied()) {
            if (spot.entryTime <= 0) return -1;

            double seconds = std::difftime(std::time(nullptr), spot.entryTime);
            if (seconds < 0) return -1;

            return std::max(1, static_cast<int>(std::ceil(seconds / 3600.0)));
        }
    }
    return -1;
}

int ParkingSystem::available() const {
    int count = 0;
    for (const auto& spot : spots_) if (!spot.occupied()) ++count;
    return count;
}
int ParkingSystem::occupiedCount() const {
    return capacity() - available();
}
int ParkingSystem::capacity() const { return static_cast<int>(spots_.size()); }
const std::vector<ParkingSpot>& ParkingSystem::spots() const { return spots_; }
void ParkingSystem::printStatus() const {
    std::cout << "Available: " << available() << "/" << capacity() << '\n';

    for (const auto& spot : spots_) {
        std::cout << "Spot " << spot.number << ": "
                  << (spot.occupied() ? spot.plate : "Available") << '\n';
    }
}

bool ParkingSystem::save(const std::string& path) const {
    std::ofstream out(path, std::ios::trunc);
    if (!out) return false;
    out << spots_.size() << '\n';
    for (const auto& spot : spots_)
    out << std::quoted(spot.plate) << ' ' << spot.entryTime << '\n';
    return static_cast<bool>(out);
}

bool ParkingSystem::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    int capacity = 0;
    if (!(in >> capacity) || capacity != this->capacity()) return false;
    std::vector<ParkingSpot> loaded;
    for (int i = 1; i <= capacity; ++i) {
        std::string plate;
        std::time_t entryTime = 0;
        if (!(in >> std::quoted(plate) >> entryTime)) return false;
        if (!plate.empty() && !validPlate(plate)) return false;
        for (const auto& spot : loaded) if (!plate.empty() && spot.plate == plate) return false;
        loaded.push_back({i, plate, entryTime});
    }
    std::string extra;
    if (in >> extra) return false;
    spots_ = std::move(loaded);
    return true;
}
