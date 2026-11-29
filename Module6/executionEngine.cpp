#include "executionEngine.h"
#include <iomanip>
#include <sstream>
using namespace std;

ExecutionEngine::ExecutionEngine() {
    graph = NULL;
    inventory = NULL;
    orders = NULL;
    robots = NULL;
    assignment = NULL;
}

void ExecutionEngine::connect(WarehouseGraph* g, Inventory* inv, OrderManager* o, RobotFleet* r, AssignmentEngine* a) {
    graph = g;
    inventory = inv;
    orders = o;
    robots = r;
    assignment = a;
}

// first trip that is not done yet
Trip* ExecutionEngine::getNextTrip(PickingPlan* plan) {
    Trip* t = plan->trips;
    while (t != NULL) {
        if (!t->done)
            return t;
        t = t->next;
    }
    return NULL;
}

// reads a whole line and accepts only a number in range
int ExecutionEngine::readChoice(int low, int high) {
    string line;
    while (true) {
        if (!getline(cin, line))
            return 0;
        stringstream ss(line);
        int value;
        char extra;
        if (ss >> value && !(ss >> extra) && value >= low && value <= high)
            return value;
        if (line != "")
            cout << "Invalid choice. Enter " << low << " to " << high << ": ";
    }
}

// ---------- display ----------

void ExecutionEngine::displayAssignedPlan(string orderID) {
    PickingPlan* plan = assignment->getPlan(orderID);
    if (plan == NULL) {
        cout << "Order " << orderID << " has no assigned plan." << endl;
        return;
    }
    assignment->displayPickingPlan(plan);
}

// ---------- checks (nothing is changed here) ----------

// every leg is run through Dijkstra again; a different route means a pathway changed
bool ExecutionEngine::validateRoutes(PickingPlan* plan, Trip* trip, string& reason) {
    Robot* robot = robots->searchRobot(plan->robotID);
    string current = robot->getLocationID();

    if (current != trip->startLocation) {
        reason = "robot is not at the trip start, use Recalculate Route";
        return false;
    }

    PickingStop* s = trip->stops;
    while (s != NULL) {
        Route route;
        if (!graph->findShortestRoute(current, s->locationID, route)) {
            reason = "rack " + s->rackID + " is unreachable";
            return false;
        }
        if (route.toString() != s->route) {
            reason = "a pathway on the route to " + s->rackID + " has changed, use Recalculate Route";
            return false;
        }
        current = s->locationID;
        s = s->next;
    }

    Route route;
    if (!graph->findShortestRoute(current, trip->packingStation, route)) {
        reason = "packing station " + trip->packingStation + " is unreachable";
        return false;
    }
    if (route.toString() != trip->packingRoute) {
        reason = "a pathway on the route to the packing station has changed, use Recalculate Route";
        return false;
    }
    return true;
}

bool ExecutionEngine::checkBattery(Trip* trip, Robot* robot, string& reason) {
    if (robot->getBattery() < trip->battery + BATTERY_RESERVE) {
        stringstream ss;
        ss << fixed << setprecision(1) << "battery " << robot->getBattery() << "% but trip needs "
           << trip->battery + BATTERY_RESERVE << "% with reserve";
        reason = ss.str();
        return false;
    }
    return true;
}

bool ExecutionEngine::checkCapacity(Trip* trip, Robot* robot, string& reason) {
    if (trip->weight > robot->getCapacity() + 0.0001) {
        reason = "trip weight is more than robot capacity";
        return false;
    }
    return true;
}

// reserved stock must still be in every rack of this trip
bool ExecutionEngine::checkStock(PickingPlan* plan, Trip* trip, string& reason) {
    if (!inventory->validateReservation(plan->orderID)) {
        reason = "order has no reservations left";
        return false;
    }

    PickingStop* s = trip->stops;
    while (s != NULL) {
        if (s->collected) {
            reason = "rack " + s->rackID + " was already collected";
            return false;
        }
        PlannedItem* item = s->items;
        while (item != NULL) {
            RackStockInfo info;
            if (!inventory->getRackStockInfo(item->productID, s->rackID, info) ||
                info.reservedQuantity < item->quantity || info.totalQuantity < item->quantity) {
                reason = "reserved stock of " + item->productID + " in " + s->rackID + " is missing";
                return false;
            }
            item = item->next;
        }
        s = s->next;
    }
    return true;
}

bool ExecutionEngine::validateTrip(PickingPlan* plan, Trip* trip, string& reason) {
    Robot* robot = robots->searchRobot(plan->robotID);
    if (robot == NULL) {
        reason = "robot " + plan->robotID + " not found";
        return false;
    }
    if (robot->getStatus() != RobotStatus::ROBOT_ASSIGNED || robot->getAssignedOrderID() != plan->orderID) {
        reason = "robot " + plan->robotID + " is not assigned to this order";
        return false;
    }
    if (!validateRoutes(plan, trip, reason))
        return false;
    if (!checkBattery(trip, robot, reason))
        return false;
    if (!checkCapacity(trip, robot, reason))
        return false;
    if (!checkStock(plan, trip, reason))
        return false;
    return true;
}

// ---------- recalculate ----------

// runs Dijkstra again between the same stops of every trip not done yet
bool ExecutionEngine::recalculateRoute(string orderID) {
    PickingPlan* plan = assignment->getPlan(orderID);
    if (plan == NULL) {
        cout << "Order " << orderID << " has no assigned plan." << endl;
        return false;
    }
    Trip* trip = getNextTrip(plan);
    if (trip == NULL)
        return false;

    Robot* robot = robots->searchRobot(plan->robotID);
    string start = robot->getLocationID();

    // check every remaining trip first, so a failure changes nothing
    Trip* t = trip;
    while (t != NULL) {
        Trip temp = *t;
        if (!assignment->calculateTripCost(&temp, robot, start)) {
            cout << "Rack " << t->stops->rackID << " or its packing station is unreachable." << endl;
            cout << "Use Cancel Assignment so the order can be re-planned." << endl;
            return false;
        }
        start = temp.packingStation;
        t = t->next;
    }

    start = robot->getLocationID();
    t = trip;
    while (t != NULL) {
        assignment->calculateTripCost(t, robot, start);
        start = t->packingStation;
        t = t->next;
    }
    plan->totalDistance = assignment->calculatePlanDistance(plan);
    plan->totalBattery = assignment->calculateBatteryConsumption(plan);

    cout << "Route recalculated for the remaining trips." << endl;
    return true;
}

// ---------- execute ----------

// one consume call for the whole trip, so it is all-or-nothing
bool ExecutionEngine::collectProducts(PickingPlan* plan, Trip* trip) {
    StockAllocation list[MAX_ALLOCATIONS];
    int count = 0;

    PickingStop* s = trip->stops;
    while (s != NULL) {
        PlannedItem* item = s->items;
        while (item != NULL && count < MAX_ALLOCATIONS) {
            list[count].productID = item->productID;
            list[count].rackID = s->rackID;
            list[count].quantity = item->quantity;
            count++;
            item = item->next;
        }
        s = s->next;
    }

    if (inventory->consumeReservedStock(plan->orderID, list, count) != ResultCode::SUCCESS)
        return false;

    s = trip->stops;
    while (s != NULL) {
        s->collected = true;
        cout << "Visit Rack " << s->rackID << endl;
        PlannedItem* item = s->items;
        while (item != NULL) {
            cout << "Collect " << item->productID << ": " << item->quantity << " units" << endl;
            item = item->next;
        }
        s = s->next;
    }
    return true;
}

bool ExecutionEngine::deliverProducts(PickingPlan* plan, Trip* trip) {
    PickingStop* s = trip->stops;
    while (s != NULL) {
        PlannedItem* item = s->items;
        while (item != NULL) {
            orders->updateDeliveredQuantity(plan->orderID, item->productID, item->quantity);
            item = item->next;
        }
        s = s->next;
    }
    cout << "Delivered to Packing Station " << trip->packingStation << endl;
    return true;
}

// validate first, then apply
bool ExecutionEngine::executeTrip(string orderID) {
    PickingPlan* plan = assignment->getPlan(orderID);
    if (plan == NULL) {
        cout << "Order " << orderID << " has no assigned plan." << endl;
        return false;
    }
    Trip* trip = getNextTrip(plan);
    if (trip == NULL)
        return finishOrder(plan);

    string reason;
    if (!validateTrip(plan, trip, reason)) {
        cout << "Trip " << trip->tripNo << " cannot start: " << reason << endl;
        cout << "No data was changed." << endl;
        return false;
    }

    cout << "\nExecuting trip " << trip->tripNo << " of order " << orderID << endl;
    if (!collectProducts(plan, trip)) {
        cout << "Collection failed. No data was changed." << endl;
        return false;
    }
    deliverProducts(plan, trip);

    Robot* robot = robots->searchRobot(plan->robotID);
    robots->updateBattery(robot->getRobotID(), robot->getBattery() - trip->battery);
    robots->updateLocation(robot->getRobotID(), trip->packingStation);
    trip->done = true;

    cout << fixed << setprecision(1);
    cout << "Robot " << robot->getRobotID() << " is at " << robot->getLocationID()
         << " with " << robot->getBattery() << "% battery" << endl;

    if (getNextTrip(plan) == NULL)
        finishOrder(plan);
    else
        cout << "Order " << orderID << " is Partially Fulfilled. Next trip is waiting." << endl;
    return true;
}

// ---------- cancel and finish ----------

// releases uncollected stock, frees the robot, order goes back to the queue front
bool ExecutionEngine::cancelAssignment(string orderID) {
    PickingPlan* plan = assignment->getPlan(orderID);
    if (plan == NULL) {
        cout << "Order " << orderID << " has no assigned plan." << endl;
        return false;
    }

    inventory->releaseOrderReservations(orderID);
    robots->releaseRobot(plan->robotID);
    orders->setOrderStatus(orderID, OrderStatus::PENDING);
    orders->insertAtQueueFront(orderID);
    assignment->removePlan(orderID);

    cout << "Assignment cancelled. Order " << orderID << " is Pending at the front of the queue." << endl;
    return true;
}

bool ExecutionEngine::finishOrder(PickingPlan* plan) {
    string orderID = plan->orderID;
    robots->releaseRobot(plan->robotID);

    if (orders->isOrderCompleted(orderID))
        cout << "Order " << orderID << " is Completed." << endl;
    else
        cout << "Order " << orderID << " is Partially Fulfilled." << endl;

    assignment->removePlan(orderID);
    return true;
}

// ---------- console task ----------

void ExecutionEngine::executePickingTask(string orderID) {
    while (assignment->getPlan(orderID) != NULL) {
        cout << "\n=====================================" << endl;
        cout << "   EXECUTE PICKING TASK" << endl;
        cout << "=====================================" << endl;
        displayAssignedPlan(orderID);

        cout << "\n1. Execute Trip" << endl;
        cout << "2. Recalculate Route" << endl;
        cout << "3. Cancel Assignment" << endl;
        cout << "4. Assign but not execute now" << endl;
        cout << "Enter choice: ";

        int choice = readChoice(1, 4);
        if (choice == 0) {
            cout << "Input ended. Leaving the plan assigned." << endl;
            return;
        }
        if (choice == 1)
            executeTrip(orderID);
        else if (choice == 2)
            recalculateRoute(orderID);
        else if (choice == 3)
            cancelAssignment(orderID);
        else {
            cout << "Plan kept. Order " << orderID << " can be executed later." << endl;
            return;
        }
    }
}
