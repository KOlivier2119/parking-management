#include <iostream>
#include <string>
#include <unordered_map>
#include <map>
#include <vector>
#include <queue>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <stdexcept>
#include <limits>
#include <clocale>
#include <cctype>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    setlocale(LC_ALL, "");
}

//ENUMERATIONS
enum class VehicleType { Motorcycle, Car, Truck };
enum class SlotStatus  { Available, Occupied };

string vehicleTypeToStr(VehicleType t) {
    switch (t) {
        case VehicleType::Motorcycle: return "Motorcycle";
        case VehicleType::Car:        return "Car";
        case VehicleType::Truck:      return "Truck";
    }
    return "Unknown";
}

// Returns false and sets vt if valid; returns false on bad input
bool strToVehicleType(const string& s, VehicleType& vt) {
    string trimmed = s;
    // trim leading/trailing whitespace
    trimmed.erase(0, trimmed.find_first_not_of(" \t\r\n"));
    trimmed.erase(trimmed.find_last_not_of(" \t\r\n") + 1);

    // lowercase copy for comparison
    string lower = trimmed;
    transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    if (trimmed == "1" || lower == "motorcycle") { vt = VehicleType::Motorcycle; return true; }
    if (trimmed == "2" || lower == "car")         { vt = VehicleType::Car;        return true; }
    if (trimmed == "3" || lower == "truck")       { vt = VehicleType::Truck;      return true; }
    return false;
}

//time
time_t currentTime() { return time(nullptr); }

string formatTime(time_t t) {
    char buf[64];
    struct tm* ti = localtime(&t);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", ti);
    return string(buf);
}

int ceilHours(time_t start, time_t end) {
    double seconds = difftime(end, start);
    if (seconds <= 0) return 1;
    int full  = (int)(seconds / 3600);
    int extra = (int)((int)seconds % 3600);
    return (extra > 0) ? full + 1 : max(full, 1);
}

// Trim whitespace from both ends
string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Convert to upper
string toUpperStr(string s) {
    transform(s.begin(), s.end(), s.begin(), ::toupper);
    return s;
}

// Returns true if the string has only alphanumeric + hyphen/underscore chars
bool isValidId(const string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!isalnum((unsigned char)c) && c != '-' && c != '_')
            return false;
    }
    return true;
}

// Returns true if string contains only alphanumeric + common plate chars
bool isValidPlate(const string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!isalnum((unsigned char)c) && c != '-' && c != ' ')
            return false;
    }
    return true;
}

// ============================================================
//  PARKING SLOT
// ============================================================

struct ParkingSlot {
    string      slotId;
    VehicleType vehicleType;
    string      zone;
    SlotStatus  status;

    ParkingSlot() = default;
    ParkingSlot(const string& id, VehicleType vt, const string& z)
        : slotId(id), vehicleType(vt), zone(z), status(SlotStatus::Available) {}
};

// ============================================================
//  VEHICLE RECORD
// ============================================================

struct VehicleRecord {
    string      plate;
    VehicleType vehicleType;
    time_t      entryTime;
    string      slotId;

    VehicleRecord() = default;
    VehicleRecord(const string& p, VehicleType vt, time_t et, const string& sid)
        : plate(p), vehicleType(vt), entryTime(et), slotId(sid) {}
};

// ============================================================
//  PARKING TRANSACTION
// ============================================================

struct ParkingTransaction {
    string      plate;
    VehicleType vehicleType;
    string      slotId;
    time_t      entryTime;
    time_t      exitTime;
    int         durationHours;
    double      fee;
    double      rateUsed;

    ParkingTransaction() = default;
    ParkingTransaction(const VehicleRecord& vr, time_t exitT,
                       int dur, double f, double rate)
        : plate(vr.plate), vehicleType(vr.vehicleType), slotId(vr.slotId),
          entryTime(vr.entryTime), exitTime(exitT),
          durationHours(dur), fee(f), rateUsed(rate) {}
};

// ============================================================
//  PRICING ENGINE
// ============================================================

class PricingEngine {
    unordered_map<int, double> rates_;

public:
    PricingEngine() {
        rates_[(int)VehicleType::Motorcycle] = 500.0;
        rates_[(int)VehicleType::Car]        = 1000.0;
        rates_[(int)VehicleType::Truck]      = 2000.0;
    }

    double getRate(VehicleType vt) const {
        return rates_.at((int)vt);
    }

    void setRate(VehicleType vt, double price) {
        if (price <= 0)
            throw invalid_argument("Rate must be a positive number.");
        if (price > 1000000)
            throw invalid_argument("Rate seems unreasonably large (max 1,000,000 RWF/hr).");
        rates_[(int)vt] = price;
        cout << "  [OK] Rate for " << vehicleTypeToStr(vt)
             << " updated to " << fixed << setprecision(0) << price << " RWF/hr\n";
    }

    double calculateFee(VehicleType vt, int hours) const {
        return getRate(vt) * hours;
    }

    void printRates() const {
        cout << "\n  Current Parking Rates:\n";
        cout << "  +--------------+-----------------+\n";
        cout << "  | Vehicle Type | Rate (RWF/hr)   |\n";
        cout << "  +--------------+-----------------+\n";
        for (auto& [k, v] : rates_) {
            cout << "  | " << setw(12) << left << vehicleTypeToStr((VehicleType)k)
                 << " | " << setw(15) << right << fixed << setprecision(0) << v << " |\n";
        }
        cout << "  +--------------+-----------------+\n";
    }
};

// ============================================================
//  PARKING MANAGER
// ============================================================

class ParkingManager {
    unordered_map<string, ParkingSlot>    slots_;
    map<int, queue<string>>               availableSlots_;
    unordered_map<string, VehicleRecord>  activeVehicles_;
    vector<ParkingTransaction>            history_;
    unordered_map<string, string>         plateToSlot_;
    PricingEngine                         pricing_;

    bool slotExists(const string& id) const {
        return slots_.find(id) != slots_.end();
    }

    bool isVehicleParked(const string& plate) const {
        return plateToSlot_.find(plate) != plateToSlot_.end();
    }

public:
    // ---- Task 1: Slot Configuration ----

    void addSlot(const string& rawId, VehicleType vt, const string& rawZone) {
        string id   = toUpperStr(trim(rawId));
        string zone = trim(rawZone);

        if (id.empty())
            throw invalid_argument("Slot ID cannot be empty.");
        if (!isValidId(id))
            throw invalid_argument("Slot ID '" + id + "' contains invalid characters. Use letters, digits, hyphens, or underscores only.");
        if (id.length() > 10)
            throw invalid_argument("Slot ID is too long (max 10 characters).");
        if (zone.empty())
            throw invalid_argument("Zone cannot be empty.");
        if (zone.length() > 20)
            throw invalid_argument("Zone name is too long (max 20 characters).");
        if (slotExists(id))
            throw invalid_argument("Slot ID '" + id + "' already exists.");

        slots_[id] = ParkingSlot(id, vt, zone);
        availableSlots_[(int)vt].push(id);

        cout << "  [OK] Slot " << id << " (" << vehicleTypeToStr(vt)
             << ", Zone: " << zone << ") added successfully.\n";
    }

    void listSlots() const {
        if (slots_.empty()) { cout << "  No slots configured.\n"; return; }

        cout << "\n  +---------+--------------+--------+-----------+\n";
        cout <<   "  | Slot ID | Vehicle Type | Zone   | Status    |\n";
        cout <<   "  +---------+--------------+--------+-----------+\n";

        vector<pair<string,ParkingSlot>> sorted(slots_.begin(), slots_.end());
        sort(sorted.begin(), sorted.end(), [](auto& a, auto& b){ return a.first < b.first; });

        for (auto& [id, s] : sorted) {
            string status = (s.status == SlotStatus::Available) ? "Available" : "Occupied";
            cout << "  | " << setw(7) << left  << s.slotId
                 << " | " << setw(12) << left  << vehicleTypeToStr(s.vehicleType)
                 << " | " << setw(6)  << left  << s.zone
                 << " | " << setw(9)  << left  << status << " |\n";
        }
        cout << "  +---------+--------------+--------+-----------+\n";
    }

    // ---- Task 2: Vehicle Entry ----

    void vehicleEntry(const string& rawPlate, VehicleType vt) {
        string plate = toUpperStr(trim(rawPlate));

        if (plate.empty())
            throw invalid_argument("Plate number cannot be empty.");
        if (!isValidPlate(plate))
            throw invalid_argument("Plate '" + plate + "' contains invalid characters. Use letters, digits, hyphens, or spaces only.");
        if (plate.length() > 15)
            throw invalid_argument("Plate number is too long (max 15 characters).");
        if (isVehicleParked(plate))
            throw logic_error("Vehicle '" + plate + "' is already parked in the system.");

        auto& q = availableSlots_[(int)vt];
        if (q.empty())
            throw runtime_error("No available slot for " + vehicleTypeToStr(vt) + ". All slots of this type are occupied.");

        string slotId = q.front(); q.pop();
        slots_[slotId].status = SlotStatus::Occupied;

        time_t now = currentTime();
        VehicleRecord rec(plate, vt, now, slotId);
        activeVehicles_[plate] = rec;
        plateToSlot_[plate]    = slotId;

        cout << "\n  +----- ENTRY TICKET ----------------------------------------+\n";
        cout << "  | Plate     : " << setw(44) << left << plate                 << "|\n";
        cout << "  | Type      : " << setw(44) << left << vehicleTypeToStr(vt)  << "|\n";
        cout << "  | Slot      : " << setw(44) << left << slotId                << "|\n";
        cout << "  | Entry Time: " << setw(44) << left << formatTime(now)       << "|\n";
        cout << "  +-----------------------------------------------------------+\n";
    }

    // ---- Task 3 + 4: Vehicle Exit ----

    void vehicleExit(const string& rawPlate) {
        string plate = toUpperStr(trim(rawPlate));

        if (plate.empty())
            throw invalid_argument("Plate number cannot be empty.");

        auto it = activeVehicles_.find(plate);
        if (it == activeVehicles_.end())
            throw logic_error("Vehicle '" + plate + "' is not currently parked in the system.");

        VehicleRecord& rec = it->second;
        time_t now   = currentTime();
        int    hours = ceilHours(rec.entryTime, now);
        double rate  = pricing_.getRate(rec.vehicleType);
        double fee   = pricing_.calculateFee(rec.vehicleType, hours);

        slots_[rec.slotId].status = SlotStatus::Available;
        availableSlots_[(int)rec.vehicleType].push(rec.slotId);

        ParkingTransaction txn(rec, now, hours, fee, rate);
        history_.push_back(txn);

        activeVehicles_.erase(plate);
        plateToSlot_.erase(plate);

        cout << "\n  +----- EXIT RECEIPT ----------------------------------------+\n";
        cout << "  | Plate       : " << setw(42) << left << plate                                         << "|\n";
        cout << "  | Type        : " << setw(42) << left << vehicleTypeToStr(txn.vehicleType)            << "|\n";
        cout << "  | Slot        : " << setw(42) << left << txn.slotId                                    << "|\n";
        cout << "  | Entry Time  : " << setw(42) << left << formatTime(txn.entryTime)                    << "|\n";
        cout << "  | Exit Time   : " << setw(42) << left << formatTime(txn.exitTime)                     << "|\n";
        cout << "  | Duration    : " << setw(42) << left << (to_string(txn.durationHours) + " hr(s)")    << "|\n";
        cout << "  | Rate Used   : " << setw(42) << left << (to_string((int)txn.rateUsed) + " RWF/hr")  << "|\n";
        cout << "  | TOTAL FEE   : " << setw(42) << left << (to_string((int)txn.fee) + " RWF")          << "|\n";
        cout << "  +-----------------------------------------------------------+\n";
    }

    // ---- Task 5: Reports ----

    void reportAvailableSlots() const {
        cout << "\n  === Available Slots ===\n";
        bool found = false;
        vector<pair<string,ParkingSlot>> sorted(slots_.begin(), slots_.end());
        sort(sorted.begin(), sorted.end(), [](auto& a, auto& b){ return a.first < b.first; });
        for (auto& [id, s] : sorted) {
            if (s.status == SlotStatus::Available) {
                cout << "  Slot " << setw(8) << left << s.slotId
                     << " | " << setw(12) << left << vehicleTypeToStr(s.vehicleType)
                     << " | Zone: " << s.zone << "\n";
                found = true;
            }
        }
        if (!found) cout << "  No available slots at this time.\n";
    }

    void reportParkedVehicles() const {
        cout << "\n  === Currently Parked Vehicles ===\n";
        if (activeVehicles_.empty()) { cout << "  No vehicles currently parked.\n"; return; }

        cout << "  +-----------+--------------+---------+---------------------+\n";
        cout << "  | Plate     | Type         | Slot    | Entry Time          |\n";
        cout << "  +-----------+--------------+---------+---------------------+\n";
        for (auto& [plate, rec] : activeVehicles_) {
            cout << "  | " << setw(9)  << left << rec.plate
                 << " | " << setw(12) << left << vehicleTypeToStr(rec.vehicleType)
                 << " | " << setw(7)  << left << rec.slotId
                 << " | " << setw(19) << left << formatTime(rec.entryTime) << " |\n";
        }
        cout << "  +-----------+--------------+---------+---------------------+\n";
    }

    void reportVehicleHistory(const string& rawPlate) const {
        string plate = toUpperStr(trim(rawPlate));
        if (plate.empty()) { cout << "  [!] Plate number cannot be empty.\n"; return; }

        cout << "\n  === Parking History: " << plate << " ===\n";
        bool found = false;
        for (auto& txn : history_) {
            if (txn.plate == plate) {
                cout << "  Slot: " << txn.slotId
                     << " | Entry: " << formatTime(txn.entryTime)
                     << " | Exit: "  << formatTime(txn.exitTime)
                     << " | " << txn.durationHours << " hr(s)"
                     << " | Fee: "   << fixed << setprecision(0) << txn.fee << " RWF\n";
                found = true;
            }
        }
        if (!found) cout << "  No history found for plate '" << plate << "'.\n";
    }

    void reportDailyRevenue() const {
        time_t now = currentTime();
        struct tm today = *localtime(&now);
        today.tm_hour = 0; today.tm_min = 0; today.tm_sec = 0;
        time_t startOfDay = mktime(&today);

        double total = 0.0;
        int    count = 0;
        for (auto& txn : history_) {
            if (txn.exitTime >= startOfDay) { total += txn.fee; count++; }
        }
        cout << "\n  === Daily Revenue Report ===\n";
        cout << "  Date           : " << formatTime(startOfDay).substr(0, 10) << "\n";
        cout << "  Transactions   : " << count << "\n";
        cout << "  Total Revenue  : " << fixed << setprecision(0) << total << " RWF\n";
    }

    void reportAllHistory() const {
        cout << "\n  === Full Transaction History ===\n";
        if (history_.empty()) { cout << "  No transactions recorded.\n"; return; }
        for (size_t i = 0; i < history_.size(); ++i) {
            auto& txn = history_[i];
            cout << "  #" << (i+1)
                 << " | " << txn.plate
                 << " | " << vehicleTypeToStr(txn.vehicleType)
                 << " | Slot " << txn.slotId
                 << " | " << txn.durationHours << " hr(s)"
                 << " | " << fixed << setprecision(0) << txn.fee << " RWF"
                 << " | Rate: " << txn.rateUsed << " RWF/hr\n";
        }
    }

    PricingEngine& pricing()             { return pricing_; }
    const PricingEngine& pricing() const { return pricing_; }
};

// ============================================================
//  ROBUST INPUT HELPERS
// ============================================================

void printHeader() {
    cout << "\n";
    cout << "  +--------------------------------------------------+\n";
    cout << "  |   KIGALI CITY SMART PARKING MANAGEMENT SYSTEM   |\n";
    cout << "  +--------------------------------------------------+\n";
}

void printMenu() {
    cout << "\n  +---------------------------------------------+\n";
    cout << "  |              MAIN MENU                      |\n";
    cout << "  +---------------------------------------------+\n";
    cout << "  |  SLOT MANAGEMENT                            |\n";
    cout << "  |  1. Add Parking Slot                        |\n";
    cout << "  |  2. View All Slots                          |\n";
    cout << "  +---------------------------------------------+\n";
    cout << "  |  VEHICLE OPERATIONS                         |\n";
    cout << "  |  3. Vehicle Entry                           |\n";
    cout << "  |  4. Vehicle Exit                            |\n";
    cout << "  +---------------------------------------------+\n";
    cout << "  |  PRICING                                    |\n";
    cout << "  |  5. View Current Rates                      |\n";
    cout << "  |  6. Update Parking Rate                     |\n";
    cout << "  +---------------------------------------------+\n";
    cout << "  |  REPORTS                                    |\n";
    cout << "  |  7. Available Slots Report                  |\n";
    cout << "  |  8. Currently Parked Vehicles               |\n";
    cout << "  |  9. Vehicle History by Plate                |\n";
    cout << "  |  10. Daily Revenue Report                   |\n";
    cout << "  |  11. Full Transaction History               |\n";
    cout << "  +---------------------------------------------+\n";
    cout << "  |  0. Exit System                             |\n";
    cout << "  +---------------------------------------------+\n";
}

// Reads a full line; returns -1 if input is not a valid integer,
// otherwise returns the parsed integer.
// Never leaves cin in a broken state.
int readMenuChoice(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        // EOF / stream failure
        cin.clear();
        return -1;
    }
    string t = trim(line);
    if (t.empty()) return -1;

    // Reject if any character is non-digit (allow leading minus)
    size_t start = 0;
    if (t[0] == '-') start = 1;
    if (start >= t.size()) return -1; // bare "-"
    for (size_t i = start; i < t.size(); ++i) {
        if (!isdigit((unsigned char)t[i])) return -1;
    }

    try {
        int val = stoi(t);
        return val;
    } catch (...) {
        return -1;
    }
}

// Reads a non-empty trimmed string; re-prompts if blank
string readString(const string& prompt) {
    while (true) {
        cout << prompt;
        string s;
        if (!getline(cin, s)) {
            cin.clear();
            cout << "  [!] Input error. Please try again.\n";
            continue;
        }
        string t = trim(s);
        if (!t.empty()) return t;
        cout << "  [!] Input cannot be empty. Please try again.\n";
    }
}

// Reads a vehicle type with re-prompting on invalid input
VehicleType readVehicleType() {
    while (true) {
        cout << "  Vehicle type (1=Motorcycle, 2=Car, 3=Truck): ";
        string line;
        if (!getline(cin, line)) {
            cin.clear();
            cout << "  [!] Input error. Please try again.\n";
            continue;
        }
        VehicleType vt;
        if (strToVehicleType(line, vt)) return vt;
        cout << "  [!] Invalid vehicle type. Enter 1, 2, 3, or the type name (Motorcycle/Car/Truck).\n";
    }
}

// Reads a positive double rate with re-prompting on invalid input
double readPositiveDouble(const string& prompt) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) {
            cin.clear();
            cout << "  [!] Input error. Please try again.\n";
            continue;
        }
        string t = trim(line);
        if (t.empty()) {
            cout << "  [!] Input cannot be empty.\n";
            continue;
        }
        // Check characters: digits, at most one dot
        bool hasDot = false;
        bool valid  = true;
        size_t start = 0;
        for (size_t i = start; i < t.size(); ++i) {
            if (t[i] == '.') {
                if (hasDot) { valid = false; break; }
                hasDot = true;
            } else if (!isdigit((unsigned char)t[i])) {
                valid = false; break;
            }
        }
        if (!valid || t == "." ) {
            cout << "  [!] Invalid number. Please enter a positive numeric value (e.g. 1500).\n";
            continue;
        }
        try {
            double val = stod(t);
            if (val <= 0) {
                cout << "  [!] Rate must be greater than zero.\n";
                continue;
            }
            return val;
        } catch (...) {
            cout << "  [!] Invalid number. Please enter a positive numeric value.\n";
        }
    }
}

void seedDefaultData(ParkingManager& pm) {
    cout << "\n  [SYSTEM] Loading default slot configuration...\n";
    try {
        pm.addSlot("A01", VehicleType::Car,        "ZoneA");
        pm.addSlot("A02", VehicleType::Car,        "ZoneA");
        pm.addSlot("A03", VehicleType::Car,        "ZoneA");
        pm.addSlot("B01", VehicleType::Motorcycle, "ZoneB");
        pm.addSlot("B02", VehicleType::Motorcycle, "ZoneB");
        pm.addSlot("C01", VehicleType::Truck,      "ZoneC");
        pm.addSlot("C02", VehicleType::Truck,      "ZoneC");
    } catch (exception& e) {
        cout << "  [!] Seed error: " << e.what() << "\n";
    }
    cout << "  [SYSTEM] Default slots loaded. System ready.\n";
}

int main() {
    setupConsole();
    ParkingManager pm;
    printHeader();
    seedDefaultData(pm);

    int choice = -1;
    while (choice != 0) {
        printMenu();
        choice = readMenuChoice("  Choice: ");

        if (choice == -1) {
            cout << "  [!] Invalid choice. Please enter a number between 0 and 11.\n";
            continue;
        }

        try {
            switch (choice) {

            case 1: {
                string id   = readString("  Slot ID     : ");
                VehicleType vt = readVehicleType();
                string zone = readString("  Zone        : ");
                pm.addSlot(id, vt, zone);
                break;
            }

            case 2:
                pm.listSlots();
                break;

            case 3: {
                string plate = readString("  Plate Number: ");
                VehicleType vt = readVehicleType();
                pm.vehicleEntry(plate, vt);
                break;
            }

            case 4: {
                string plate = readString("  Plate Number: ");
                pm.vehicleExit(plate);
                break;
            }

            case 5:
                pm.pricing().printRates();
                break;

            case 6: {
                VehicleType vt = readVehicleType();
                double price = readPositiveDouble("  New rate (RWF/hr): ");
                pm.pricing().setRate(vt, price);
                break;
            }

            case 7:
                pm.reportAvailableSlots();
                break;

            case 8:
                pm.reportParkedVehicles();
                break;

            case 9: {
                string plate = readString("  Enter plate number: ");
                pm.reportVehicleHistory(plate);
                break;
            }

            case 10:
                pm.reportDailyRevenue();
                break;

            case 11:
                pm.reportAllHistory();
                break;

            case 0:
                cout << "\n  [SYSTEM] Shutting down. Goodbye!\n\n";
                break;

            default:
                cout << "  [!] Invalid choice. Please enter a number between 0 and 11.\n";
                break;
            }
        } catch (const invalid_argument& e) {
            cout << "\n  [VALIDATION ERROR] " << e.what() << "\n";
        } catch (const logic_error& e) {
            cout << "\n  [LOGIC ERROR] " << e.what() << "\n";
        } catch (const runtime_error& e) {
            cout << "\n  [SYSTEM ERROR] " << e.what() << "\n";
        } catch (const exception& e) {
            cout << "\n  [ERROR] " << e.what() << "\n";
        }
    }

    return 0;
}