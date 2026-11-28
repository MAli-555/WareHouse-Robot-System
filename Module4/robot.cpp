#include "Robot.h"
#include <fstream>
#include <sstream>
#include <iomanip>
using namespace std;

// --- Robot ---

Robot::Robot(string id, RobotType t, string location, double bat, double cap) {
    robotID = id;
    type = t;
    locationID = location;
    battery = bat;
    capacity = cap;
    status = AVAILABLE;
    assignedOrderID = "";
}

Robot::~Robot() {
}

string Robot::getRobotID() {
    return robotID;
}

RobotType Robot::getType() {
    return type;
}

string Robot::getLocationID() {
    return locationID;
}

double Robot::getBattery() {
    return battery;
}

double Robot::getCapacity() {
    return capacity;
}

RobotStatus Robot::getStatus() {
    return status;
}

string Robot::getAssignedOrderID() {
    return assignedOrderID;
}

string Robot::getStatusName() {
    if (status == AVAILABLE)
        return "Available";
    if (status == ROBOT_ASSIGNED)
        return "Assigned";
    if (status == WAITING_FOR_CHARGING)
        return "Waiting";
    if (status == ROBOT_CHARGING)
        return "Charging";
    return "Unavailable";
}

void Robot::setLocationID(string location) {
    locationID = location;
}

void Robot::setBattery(double bat) {
    battery = bat;
}

void Robot::setStatus(RobotStatus s) {
    status = s;
}

void Robot::setAssignedOrderID(string orderID) {
    assignedOrderID = orderID;
}

// distance x rate x (1 + 0.5 x weight / capacity)
double Robot::legConsumption(double distance, double carriedWeight) {
    return distance * getRate() * (1 + 0.5 * carriedWeight / capacity);
}

bool Robot::needsCharging() {
    return battery < LOW_BATTERY;
}

void Robot::display() {
    cout << left << setw(10) << robotID
         << setw(12) << getTypeName()
         << setw(12) << locationID
         << setw(10) << battery
         << setw(10) << capacity
         << setw(13) << getStatusName();
    if (assignedOrderID != "")
        cout << assignedOrderID;
    else
        cout << "-";
    cout << endl;
}

// ---------- Robot types ----------

Picker::Picker(string id, string location, double bat, double cap)
    : Robot(id, PICKER, location, bat, cap) {
}

double Picker::getRate() {
    return PICKER_RATE;
}

double Picker::getMaxCapacity() {
    return PICKER_MAX_CAPACITY;
}

string Picker::getTypeName() {
    return "Picker";
}

Carrier::Carrier(string id, string location, double bat, double cap)
    : Robot(id, CARRIER, location, bat, cap) {
}

double Carrier::getRate() {
    return CARRIER_RATE;
}

double Carrier::getMaxCapacity() {
    return CARRIER_MAX_CAPACITY;
}

string Carrier::getTypeName() {
    return "Carrier";
}

HeavyDuty::HeavyDuty(string id, string location, double bat, double cap)
    : Robot(id, HEAVY_DUTY, location, bat, cap) {
}

double HeavyDuty::getRate() {
    return HEAVY_RATE;
}

double HeavyDuty::getMaxCapacity() {
    return HEAVY_MAX_CAPACITY;
}

string HeavyDuty::getTypeName() {
    return "HeavyDuty";
}

// ---------- RobotFleet ----------

RobotFleet::RobotFleet() {
    head = NULL;
    tail = NULL;
    count = 0;
}

RobotFleet::~RobotFleet() {
    RobotNode* current = head;
    while (current != NULL) {
        RobotNode* temp = current;
        current = current->next;
        delete temp->robot;
        delete temp;
    }
    head = NULL;
    tail = NULL;
    count = 0;
}

void RobotFleet::addToList(Robot* r) {
    RobotNode* newNode = new RobotNode;
    newNode->robot = r;
    newNode->next = NULL;

    if (head == NULL) {
        head = newNode;
        tail = newNode;
    } else {
        tail->next = newNode;
        tail = newNode;
    }
    count++;
}

// accepts Picker, CARRIER, Heavy-Duty, heavy_duty etc.
bool RobotFleet::getTypeFromText(string text, RobotType& t) {
    string clean = "";
    for (int i = 0; i < (int)text.length(); i++) {
        char c = text[i];
        if (c >= 'a' && c <= 'z')
            c = c - 32;
        if (c >= 'A' && c <= 'Z')
            clean += c;
    }

    if (clean == "PICKER") {
        t = PICKER;
        return true;
    }
    if (clean == "CARRIER") {
        t = CARRIER;
        return true;
    }
    if (clean == "HEAVYDUTY" || clean == "HEAVY") {
        t = HEAVY_DUTY;
        return true;
    }
    return false;
}

bool RobotFleet::toNumber(string text, double& value) {
    stringstream ss(text);
    ss >> value;
    if (ss.fail())
        return false;
    char extra;
    if (ss >> extra)
        return false;
    return true;
}

bool RobotFleet::registerRobot(string id, string typeText, string location, double battery, double capacity) {
    if (id == "" || location == "") {
        cout << "Error: Robot ID and location cannot be empty." << endl;
        return false;
    }
    if (robotExists(id)) {
        cout << "Error: Robot " << id << " already exists." << endl;
        return false;
    }

    RobotType t;
    if (!getTypeFromText(typeText, t)) {
        cout << "Error: Invalid robot type '" << typeText << "'." << endl;
        return false;
    }

    if (battery < 0 || battery > 100) {
        cout << "Error: Battery must be between 0 and 100." << endl;
        return false;
    }

    double maxCap;
    if (t == PICKER)
        maxCap = PICKER_MAX_CAPACITY;
    else if (t == CARRIER)
        maxCap = CARRIER_MAX_CAPACITY;
    else
        maxCap = HEAVY_MAX_CAPACITY;

    if (capacity <= 0 || capacity > maxCap) {
        cout << "Error: Capacity for this type must be between 0 and " << maxCap << " kg." << endl;
        return false;
    }

    Robot* r;
    if (t == PICKER)
        r = new Picker(id, location, battery, capacity);
    else if (t == CARRIER)
        r = new Carrier(id, location, battery, capacity);
    else
        r = new HeavyDuty(id, location, battery, capacity);

    if (r->needsCharging())
        r->setStatus(WAITING_FOR_CHARGING);

    addToList(r);
    return true;
}

// format: RobotID|Type|LocationID|Battery|Capacity
bool RobotFleet::loadRobots(string fileName) {
    ifstream file(fileName.c_str());
    if (!file) {
        cout << "Error: Could not open " << fileName << endl;
        return false;
    }

    string line;
    int lineNo = 0;
    int loaded = 0;
    int rejected = 0;

    while (getline(file, line)) {
        lineNo++;

        if (line.length() > 0 && line[line.length() - 1] == '\r')
            line = line.substr(0, line.length() - 1);
        if (line == "")
            continue;

        stringstream ss(line);
        string id, typeText, location, batText, capText;
        getline(ss, id, '|');
        getline(ss, typeText, '|');
        getline(ss, location, '|');
        getline(ss, batText, '|');
        getline(ss, capText, '|');

        double battery, capacity;
        if (!toNumber(batText, battery) || !toNumber(capText, capacity)) {
            cout << "Line " << lineNo << " rejected: battery or capacity is not a number." << endl;
            rejected++;
            continue;
        }

        cout << "Line " << lineNo << ": ";
        if (registerRobot(id, typeText, location, battery, capacity)) {
            cout << "Robot " << id << " loaded." << endl;
            loaded++;
        } else {
            rejected++;
        }
    }

    file.close();
    cout << loaded << " robots loaded, " << rejected << " rejected." << endl;
    return loaded > 0;
}

Robot* RobotFleet::searchRobot(string id) {
    RobotNode* current = head;
    while (current != NULL) {
        if (current->robot->getRobotID() == id)
            return current->robot;
        current = current->next;
    }
    return NULL;
}

bool RobotFleet::robotExists(string id) {
    return searchRobot(id) != NULL;
}

void RobotFleet::printHeader() {
    cout << left << setw(10) << "ID"
         << setw(12) << "Type"
         << setw(12) << "Location"
         << setw(10) << "Battery"
         << setw(10) << "Capacity"
         << setw(13) << "Status"
         << "Order" << endl;
    cout << "-------------------------------------------------------------------------" << endl;
}

void RobotFleet::displayAllRobots() {
    if (head == NULL) {
        cout << "No robots in the fleet." << endl;
        return;
    }
    printHeader();
    RobotNode* current = head;
    while (current != NULL) {
        current->robot->display();
        current = current->next;
    }
    cout << "Total robots: " << count << endl;
}

void RobotFleet::displayAvailableRobots() {
    if (getAvailableRobotCount() == 0) {
        cout << "No available robots." << endl;
        return;
    }
    printHeader();
    RobotNode* current = head;
    while (current != NULL) {
        if (current->robot->getStatus() == AVAILABLE)
            current->robot->display();
        current = current->next;
    }
    cout << "Available robots: " << getAvailableRobotCount() << endl;
}

bool RobotFleet::updateBattery(string id, double newBattery) {
    Robot* r = searchRobot(id);
    if (r == NULL) {
        cout << "Error: Robot " << id << " not found." << endl;
        return false;
    }
    if (newBattery < 0 || newBattery > 100) {
        cout << "Error: Battery must be between 0 and 100." << endl;
        return false;
    }

    r->setBattery(newBattery);

    if (r->getStatus() == AVAILABLE && r->needsCharging())
        r->setStatus(WAITING_FOR_CHARGING);
    return true;
}

bool RobotFleet::updateLocation(string id, string location) {
    Robot* r = searchRobot(id);
    if (r == NULL || location == "")
        return false;
    r->setLocationID(location);
    return true;
}

bool RobotFleet::assignRobot(string id, string orderID) {
    Robot* r = searchRobot(id);
    if (r == NULL) {
        cout << "Error: Robot " << id << " not found." << endl;
        return false;
    }
    if (r->getStatus() != AVAILABLE) {
        cout << "Error: Robot " << id << " is not available." << endl;
        return false;
    }
    r->setStatus(ROBOT_ASSIGNED);
    r->setAssignedOrderID(orderID);
    return true;
}

bool RobotFleet::releaseRobot(string id) {
    Robot* r = searchRobot(id);
    if (r == NULL) {
        cout << "Error: Robot " << id << " not found." << endl;
        return false;
    }
    if (r->getStatus() != ROBOT_ASSIGNED) {
        cout << "Error: Robot " << id << " is not assigned to any order." << endl;
        return false;
    }
    r->setAssignedOrderID("");
    if (r->needsCharging())
        r->setStatus(WAITING_FOR_CHARGING);
    else
        r->setStatus(AVAILABLE);
    return true;
}

bool RobotFleet::markUnavailable(string id) {
    Robot* r = searchRobot(id);
    if (r == NULL) {
        cout << "Error: Robot " << id << " not found." << endl;
        return false;
    }
    if (r->getStatus() == ROBOT_ASSIGNED) {
        cout << "Error: Robot " << id << " is working on order " << r->getAssignedOrderID() << "." << endl;
        return false;
    }
    if (r->getStatus() == ROBOT_CHARGING) {
        cout << "Error: Robot " << id << " is charging." << endl;
        return false;
    }
    if (r->getStatus() == UNAVAILABLE) {
        cout << "Error: Robot " << id << " is already in maintenance." << endl;
        return false;
    }
    r->setStatus(UNAVAILABLE);
    return true;
}

bool RobotFleet::returnFromMaintenance(string id) {
    Robot* r = searchRobot(id);
    if (r == NULL) {
        cout << "Error: Robot " << id << " not found." << endl;
        return false;
    }
    if (r->getStatus() != UNAVAILABLE) {
        cout << "Error: Robot " << id << " is not in maintenance." << endl;
        return false;
    }
    if (r->needsCharging())
        r->setStatus(WAITING_FOR_CHARGING);
    else
        r->setStatus(AVAILABLE);
    return true;
}

// used by undo and charging
bool RobotFleet::setRobotStatus(string id, RobotStatus s) {
    Robot* r = searchRobot(id);
    if (r == NULL)
        return false;
    r->setStatus(s);
    if (s != ROBOT_ASSIGNED)
        r->setAssignedOrderID("");
    return true;
}

bool RobotFleet::isEligible(string id, double requiredBattery) {
    Robot* r = searchRobot(id);
    if (r == NULL)
        return false;
    if (r->getStatus() != AVAILABLE)
        return false;
    if (r->needsCharging())
        return false;
    if (r->getBattery() < requiredBattery + BATTERY_RESERVE)
        return false;
    return true;
}

int RobotFleet::getRobotCount() {
    return count;
}

int RobotFleet::getAvailableRobotCount() {
    int total = 0;
    RobotNode* current = head;
    while (current != NULL) {
        if (current->robot->getStatus() == AVAILABLE)
            total++;
        current = current->next;
    }
    return total;
}

Robot* RobotFleet::getRobotAt(int index) {
    if (index < 0 || index >= count)
        return NULL;
    RobotNode* current = head;
    for (int i = 0; i < index; i++)
        current = current->next;
    return current->robot;
}