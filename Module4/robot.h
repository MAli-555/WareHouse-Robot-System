#ifndef ROBOT_H
#define ROBOT_H

#include <iostream>
#include <string>
#include "../Common.h"
using namespace std;

const double PICKER_MAX_CAPACITY = 10;
const double CARRIER_MAX_CAPACITY = 25;
const double HEAVY_MAX_CAPACITY = 50;

const double PICKER_RATE = 0.20;
const double CARRIER_RATE = 0.25;
const double HEAVY_RATE = 0.35;

const double LOW_BATTERY = 20;
const double BATTERY_RESERVE = 10;

class Robot {
protected:
    string robotID;
    RobotType type;
    string locationID;
    double battery;
    double capacity;
    RobotStatus status;
    string assignedOrderID;

public:
    Robot(string id, RobotType t, string location, double bat, double cap);
    virtual ~Robot();

    virtual double getRate() = 0;
    virtual double getMaxCapacity() = 0;
    virtual string getTypeName() = 0;

    string getRobotID();
    RobotType getType();
    string getLocationID();
    double getBattery();
    double getCapacity();
    RobotStatus getStatus();
    string getAssignedOrderID();
    string getStatusName();

    void setLocationID(string location);
    void setBattery(double bat);
    void setStatus(RobotStatus s);
    void setAssignedOrderID(string orderID);

    double legConsumption(double distance, double carriedWeight);
    bool needsCharging();
    void display();
};

class Picker : public Robot {
public:
    Picker(string id, string location, double bat, double cap);
    double getRate();
    double getMaxCapacity();
    string getTypeName();
};

class Carrier : public Robot {
public:
    Carrier(string id, string location, double bat, double cap);
    double getRate();
    double getMaxCapacity();
    string getTypeName();
};

class HeavyDuty : public Robot {
public:
    HeavyDuty(string id, string location, double bat, double cap);
    double getRate();
    double getMaxCapacity();
    string getTypeName();
};

struct RobotNode {
    Robot* robot;
    RobotNode* next;
};

class RobotFleet {
private:
    RobotNode* head;
    RobotNode* tail;
    int count;

    void addToList(Robot* r);
    bool getTypeFromText(string text, RobotType& t);
    bool toNumber(string text, double& value);
    void printHeader();

public:
    RobotFleet();
    ~RobotFleet();

    bool loadRobots(string fileName);
    bool registerRobot(string id, string typeText, string location, double battery, double capacity);
    Robot* searchRobot(string id);
    bool robotExists(string id);
    void displayAllRobots();
    void displayAvailableRobots();

    bool updateBattery(string id, double newBattery);
    bool updateLocation(string id, string location);
    bool assignRobot(string id, string orderID);
    bool releaseRobot(string id);
    bool markUnavailable(string id);
    bool returnFromMaintenance(string id);
    bool setRobotStatus(string id, RobotStatus s);
    bool isEligible(string id, double requiredBattery);

    int getRobotCount();
    int getAvailableRobotCount();
    Robot* getRobotAt(int index);
};

#endif