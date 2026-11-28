#ifndef ASSIGNMENTENGINE_H
#define ASSIGNMENTENGINE_H

#include <iostream>
#include <string>
#include "../Common.h"
#include "../Module1/wareHouseGraph.h"
#include "../Module2/Inventory.h"
#include "../Module3/orderManager.h"
#include "../Module4/robot.h"
using namespace std;

const int MAX_ALLOCATIONS = 50;

// one product to collect at a stop
struct PlannedItem {
    string productID;
    int quantity;
    double unitWeight;
    PlannedItem* next;
};

// one rack visit inside a trip
struct PickingStop {
    string rackID;
    string locationID;
    string route;
    int legDistance;
    double weight;
    bool collected;
    PlannedItem* items;
    PickingStop* next;
};

struct Trip {
    int tripNo;
    string startLocation;
    PickingStop* stops;
    string packingStation;
    string packingRoute;
    int packingDistance;
    double weight;
    int distance;
    double battery;
    bool done;
    Trip* next;
};

struct PickingPlan {
    string orderID;
    string robotID;
    StockAllocation allocations[MAX_ALLOCATIONS];
    int allocationCount;
    Trip* trips;
    int tripCount;
    double totalWeight;
    int totalDistance;
    double totalBattery;
    PickingPlan* next;
};

class AssignmentEngine {
private:
    WarehouseGraph* graph;
    Inventory* inventory;
    OrderManager* orders;
    RobotFleet* robots;

    PickingPlan* plans;
    int planCount;

    PickingStop* newStop(string rackID, string locationID);
    void addItem(PickingStop* stop, string productID, int quantity, double unitWeight);
    void deleteStops(PickingStop* head);
    void deleteTrips(Trip* head);
    int allocatedFrom(PickingPlan* plan, string productID, string rackID);
    bool getOrderWeights(string orderID, double& totalWeight, double& heaviestUnit);
    bool checkEligibility(Robot* robot, double totalWeight, double heaviestUnit, string& reason);
    bool hasEnoughStock(string orderID, string& reason);

public:
    AssignmentEngine();
    ~AssignmentEngine();

    void connect(WarehouseGraph* g, Inventory* inv, OrderManager* o, RobotFleet* r);

    bool processNextOrder();
    bool allocateStock(PickingPlan* plan, string start, string& reason);
    PickingStop* buildVisitSequence(PickingPlan* plan, string start);
    bool buildTrips(PickingPlan* plan, PickingStop* sequence, Robot* robot, string& reason);
    bool calculateTripCost(Trip* trip, Robot* robot, string start);
    int calculatePlanDistance(PickingPlan* plan);
    double calculateBatteryConsumption(PickingPlan* plan);
    PickingPlan* generatePlan(string orderID, Robot* robot, string& reason);
    Robot* selectBestRobot(string orderID, PickingPlan*& bestPlan);
    void displayPickingPlan(PickingPlan* plan);
    bool confirmPlan(PickingPlan* plan);

    PickingPlan* getPlan(string orderID);
    int getPlanCount();
    PickingPlan* getPlanAt(int index);
    bool removePlan(string orderID);
    void deletePlan(PickingPlan* plan);
};

#endif
