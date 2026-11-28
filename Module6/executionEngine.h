#ifndef EXECUTIONENGINE_H
#define EXECUTIONENGINE_H

#include <iostream>
#include <string>
#include "../Common.h"
#include "../Module1/wareHouseGraph.h"
#include "../Module2/Inventory.h"
#include "../Module3/orderManager.h"
#include "../Module4/robot.h"
#include "../Module5/assignmentEngine.h"
using namespace std;

class ExecutionEngine {
private:
    WarehouseGraph* graph;
    Inventory* inventory;
    OrderManager* orders;
    RobotFleet* robots;
    AssignmentEngine* assignment;

    Trip* getNextTrip(PickingPlan* plan);
    int readChoice(int low, int high);

public:
    ExecutionEngine();

    void connect(WarehouseGraph* g, Inventory* inv, OrderManager* o, RobotFleet* r, AssignmentEngine* a);

    void displayAssignedPlan(string orderID);
    bool validateRoutes(PickingPlan* plan, Trip* trip, string& reason);
    bool recalculateRoute(string orderID);
    bool checkBattery(Trip* trip, Robot* robot, string& reason);
    bool checkCapacity(Trip* trip, Robot* robot, string& reason);
    bool checkStock(PickingPlan* plan, Trip* trip, string& reason);
    bool validateTrip(PickingPlan* plan, Trip* trip, string& reason);
    bool collectProducts(PickingPlan* plan, Trip* trip);
    bool deliverProducts(PickingPlan* plan, Trip* trip);
    bool executeTrip(string orderID);
    bool cancelAssignment(string orderID);
    bool finishOrder(PickingPlan* plan);
    void executePickingTask(string orderID);
};

#endif
