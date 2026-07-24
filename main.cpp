#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct RadarObservation {
    string plateNumber;
    string date;
    string carType;
    int speed;
    bool seatbeltFastened;
};

struct Violation {
    string ruleName;
    string description;
    int fee;
};

struct Fine {
    string plateNumber;
    vector<Violation> violations;

    int totalAmount() const {
        int total = 0;
        for (const Violation& violation : violations) {
            total += violation.fee;
        }
        return total;
    }

    void print() const {
        cout << "Traffic for car " << plateNumber
             << " Total amount: " << totalAmount() << " EGP"
             << " Violations:\n";

        for (const Violation& violation : violations) {
            cout << "- " << violation.description << " : "
                 << violation.fee << " EGP\n";
        }
    }
};

class TrafficRule {
public:
    virtual ~TrafficRule() = default;
    virtual bool isViolated(const RadarObservation& observation) const = 0;
    virtual Violation createViolation(const RadarObservation& observation) const = 0;
};

class SeatbeltRule : public TrafficRule {
public:
    bool isViolated(const RadarObservation& observation) const override {
        return !observation.seatbeltFastened;
    }

    Violation createViolation(const RadarObservation&) const override {
        return {
            "Seatbelt Rule",
            "Seatbelt not fastned",
            100
        };
    }
};

class SpeedLimitRule : public TrafficRule {
private:
    map<string, int> maxSpeedByCarType;
    int fee;

public:
    SpeedLimitRule(map<string, int> limits, int fee)
        : maxSpeedByCarType(std::move(limits)), fee(fee) {
    }

    bool isViolated(const RadarObservation& observation) const override {
        auto it = maxSpeedByCarType.find(observation.carType);
        if (it == maxSpeedByCarType.end()) {
            return false;
        }

        int maxAllowedSpeed = it->second;
        return observation.speed > maxAllowedSpeed;
    }

    Violation createViolation(const RadarObservation& observation) const override {
        int maxAllowedSpeed = maxSpeedByCarType.at(observation.carType);

        return {
            "Speed Limit Rule",
            "speed of " + to_string(observation.speed)
                + " exceeded max allowed " + to_string(maxAllowedSpeed),
            fee
        };
    }
};

class QuRadar {
private:
    vector<shared_ptr<TrafficRule>> rules;
    vector<Fine> fines;
    map<string, int> violatedRulesCount;

public:
    void addRule(const shared_ptr<TrafficRule>& rule) {
        rules.push_back(rule);
    }

    void observe(const RadarObservation& observation) {
        Fine fine;
        fine.plateNumber = observation.plateNumber;

        for (const shared_ptr<TrafficRule>& rule : rules) {
            if (rule->isViolated(observation)) {
                Violation violation = rule->createViolation(observation);
                fine.violations.push_back(violation);
                violatedRulesCount[violation.ruleName]++;
            }
        }

        if (!fine.violations.empty()) {
            fines.push_back(fine);
            fine.print();
            cout << "\n";
        }
    }

    void getAllPossibleFines() const {
        if (fines.empty()) {
            cout << "No fines issued.\n";
            return;
        }

        cout << "All possible fines:\n";
        for (const Fine& fine : fines) {
            cout << "- " << fine.plateNumber
                 << " : " << fine.totalAmount() << " EGP\n";
        }
    }

    void getAllViolatedRulesWithCount() const {
        if (violatedRulesCount.empty()) {
            cout << "No violated rules.\n";
            return;
        }

        cout << "Violated rules count:\n";
        for (const auto& entry : violatedRulesCount) {
            cout << "- " << entry.first << " : " << entry.second << "\n";
        }
    }
};

int main() {
    QuRadar radar;

    radar.addRule(make_shared<SeatbeltRule>());
    radar.addRule(make_shared<SpeedLimitRule>(
        map<string, int>{
            {"Truck", 60},
            {"Private", 80},
            {"Bus", 70}
        },
        300
    ));

    vector<RadarObservation> observations = {
        {"ABC1234", "2026-07-23", "Private", 94, false},
        {"TRK5555", "2026-07-23", "Truck", 55, true},
        {"BUS9876", "2026-07-23", "Bus", 90, true},
        {"CAR2020", "2026-07-23", "Private", 70, false}
    };

    for (const RadarObservation& observation : observations) {
        radar.observe(observation);
    }

    radar.getAllPossibleFines();
    cout << "\n";
    radar.getAllViolatedRulesWithCount();

    return 0;
}
