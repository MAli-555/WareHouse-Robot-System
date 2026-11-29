#include "assignmentEngine.h"
#include <iomanip>
#include <sstream>
using namespace std;

AssignmentEngine::AssignmentEngine() {
    graph = NULL;
    inventory = NULL;
    orders = NULL;
    robots = NULL;
    plans = NULL;
    planCount = 0;
}

AssignmentEngine::~AssignmentEngine() {
    while (plans != NULL) {
        PickingPlan* temp = plans;
        plans = plans->next;
        deletePlan(temp);
    }
}

void AssignmentEngine::connect(WarehouseGraph* g, Inventory* inv, OrderManager* o, RobotFleet* r) {
    graph = g;
    inventory = inv;
    orders = o;
    robots = r;
}

// ---------- small helpers ----------

PickingStop* AssignmentEngine::newStop(string rackID, string locationID) {
    PickingStop* s = new PickingStop;
    s->rackID = rackID;
    s->locationID = locationID;
    s->route = "";
    s->legDistance = 0;
    s->weight = 0;
    s->collected = false;
    s->items = NULL;
    s->next = NULL;
    return s;
}

// adds units to a stop, merging with the same product if already there
void AssignmentEngine::addItem(PickingStop* stop, string productID, int quantity, double unitWeight) {
    stop->weight += quantity * unitWeight;

    PlannedItem* cur = stop->items;
    PlannedItem* last = NULL;
    while (cur != NULL) {
        if (cur->productID == productID) {
            cur->quantity += quantity;
            return;
        }
        last = cur;
        cur = cur->next;
    }

    PlannedItem* item = new PlannedItem;
    item->productID = productID;
    item->quantity = quantity;
    item->unitWeight = unitWeight;
    item->next = NULL;
    if (last == NULL)
        stop->items = item;
    else
        last->next = item;
}

void AssignmentEngine::deleteStops(PickingStop* head) {
    while (head != NULL) {
        PickingStop* s = head;
        head = head->next;
        while (s->items != NULL) {
            PlannedItem* item = s->items;
            s->items = item->next;
            delete item;
        }
        delete s;
    }
}

void AssignmentEngine::deleteTrips(Trip* head) {
    while (head != NULL) {
        Trip* t = head;
        head = head->next;
        deleteStops(t->stops);
        delete t;
    }
}

void AssignmentEngine::deletePlan(PickingPlan* plan) {
    if (plan == NULL)
        return;
    deleteTrips(plan->trips);
    delete plan;
}

int AssignmentEngine::allocatedFrom(PickingPlan* plan, string productID, string rackID) {
    for (int i = 0; i < plan->allocationCount; i++)
        if (plan->allocations[i].productID == productID && plan->allocations[i].rackID == rackID)
            return plan->allocations[i].quantity;
    return 0;
}

// total weight still to deliver and the heaviest single unit
bool AssignmentEngine::getOrderWeights(string orderID, double& totalWeight, double& heaviestUnit) {
    totalWeight = 0;
    heaviestUnit = 0;
    int itemCount = orders->getOrderItemCount(orderID);
    if (itemCount <= 0)
        return false;

    for (int i = 0; i < itemCount; i++) {
        string productID;
        int required, delivered;
        orders->getOrderItemAt(orderID, i, productID, required, delivered);
        if (required - delivered <= 0)
            continue;

        double w = inventory->getProductWeight(productID);
        totalWeight += (required - delivered) * w;
        if (w > heaviestUnit)
            heaviestUnit = w;
    }
    return totalWeight > 0;
}

// type rules from the project: Picker max unit 5 kg,
// HeavyDuty only for orders above 15 kg or with a unit above 10 kg
bool AssignmentEngine::checkEligibility(Robot* robot, double totalWeight, double heaviestUnit, string& reason) {
    if (robot->getStatus() != RobotStatus::AVAILABLE) {
        reason = "not available (" + robot->getStatusName() + ")";
        return false;
    }
    if (robot->getType() == RobotType::PICKER && heaviestUnit > 5) {
        reason = "eligibility - a Picker cannot carry a unit above 5 kg";
        return false;
    }
    if (robot->getType() == RobotType::HEAVY_DUTY && totalWeight <= 15 && heaviestUnit <= 10) {
        reason = "eligibility - HeavyDuty is only for orders above 15 kg or units above 10 kg";
        return false;
    }
    if (heaviestUnit > robot->getCapacity()) {
        reason = "capacity - one unit is heavier than its capacity";
        return false;
    }
    return true;
}

// every product must exist and have enough available stock
bool AssignmentEngine::hasEnoughStock(string orderID, string& reason) {
    int itemCount = orders->getOrderItemCount(orderID);
    if (itemCount <= 0) {
        reason = "order has no items";
        return false;
    }

    for (int i = 0; i < itemCount; i++) {
        string productID;
        int required, delivered;
        orders->getOrderItemAt(orderID, i, productID, required, delivered);
        int needed = required - delivered;
        if (needed <= 0)
            continue;

        if (!inventory->searchProduct(productID)) {
            reason = "product " + productID + " does not exist";
            return false;
        }
        int available = inventory->getAvailableStock(productID);
        if (available < needed) {
            stringstream ss;
            ss << "shortage of " << productID << " (needs " << needed << ", available " << available << ")";
            reason = ss.str();
            return false;
        }
    }
    return true;
}

// ---------- allocate stock (Module 2 rack allocation rule) ----------

// reference starts at the robot and moves to each chosen rack.
// a rack that can supply everything left wins; otherwise take all from the nearest.
// ties: larger available quantity, then smaller RackID
bool AssignmentEngine::allocateStock(PickingPlan* plan, string start, string& reason) {
    plan->allocationCount = 0;
    string reference = start;

    int itemCount = orders->getOrderItemCount(plan->orderID);
    for (int i = 0; i < itemCount; i++) {
        string productID;
        int required, delivered;
        orders->getOrderItemAt(plan->orderID, i, productID, required, delivered);
        int remaining = required - delivered;

        while (remaining > 0) {
            string bestRack = "";
            int bestDist = 0;
            int bestAvail = 0;
            bool bestFull = false;

            for (int r = 0; r < graph->getRackCount(); r++) {
                string rackID = graph->getRackAt(r);
                RackStockInfo info;
                if (!inventory->getRackStockInfo(productID, rackID, info))
                    continue;

                int available = info.availableQuantity - allocatedFrom(plan, productID, rackID);
                if (available <= 0)
                    continue;

                Route route;
                if (!graph->findShortestRoute(reference, graph->getRackLocation(rackID), route))
                    continue;

                bool full = available >= remaining;
                bool better = false;
                if (bestRack == "")
                    better = true;
                else if (full && !bestFull)
                    better = true;
                else if (full == bestFull) {
                    if (route.totalDistance < bestDist)
                        better = true;
                    else if (route.totalDistance == bestDist && available > bestAvail)
                        better = true;
                    else if (route.totalDistance == bestDist && available == bestAvail && rackID < bestRack)
                        better = true;
                }

                if (better) {
                    bestRack = rackID;
                    bestDist = route.totalDistance;
                    bestAvail = available;
                    bestFull = full;
                }
            }

            if (bestRack == "") {
                reason = "no reachable rack has " + productID;
                return false;
            }
            if (plan->allocationCount == MAX_ALLOCATIONS) {
                reason = "too many racks for one order";
                return false;
            }

            int take = bestAvail;
            if (take > remaining)
                take = remaining;

            plan->allocations[plan->allocationCount].productID = productID;
            plan->allocations[plan->allocationCount].rackID = bestRack;
            plan->allocations[plan->allocationCount].quantity = take;
            plan->allocationCount++;

            remaining -= take;
            reference = graph->getRackLocation(bestRack);
        }
    }

    if (plan->allocationCount == 0) {
        reason = "order has nothing left to deliver";
        return false;
    }
    return true;
}

// ---------- visit sequence ----------

// from the robot, keep moving to the nearest rack still to visit (ties: smaller RackID)
PickingStop* AssignmentEngine::buildVisitSequence(PickingPlan* plan, string start) {
    // one stop per rack, holding all its products
    PickingStop* pending = NULL;
    for (int i = 0; i < plan->allocationCount; i++) {
        StockAllocation& a = plan->allocations[i];
        PickingStop* s = pending;
        while (s != NULL && s->rackID != a.rackID)
            s = s->next;
        if (s == NULL) {
            s = newStop(a.rackID, graph->getRackLocation(a.rackID));
            s->next = pending;
            pending = s;
        }
        addItem(s, a.productID, a.quantity, inventory->getProductWeight(a.productID));
    }

    PickingStop* result = NULL;
    PickingStop* resultTail = NULL;
    string current = start;

    while (pending != NULL) {
        PickingStop* best = NULL;
        PickingStop* bestPrev = NULL;
        int bestDist = 0;

        PickingStop* prev = NULL;
        PickingStop* cur = pending;
        while (cur != NULL) {
            Route route;
            if (graph->findShortestRoute(current, cur->locationID, route)) {
                if (best == NULL || route.totalDistance < bestDist ||
                    (route.totalDistance == bestDist && cur->rackID < best->rackID)) {
                    best = cur;
                    bestPrev = prev;
                    bestDist = route.totalDistance;
                }
            }
            prev = cur;
            cur = cur->next;
        }

        if (best == NULL) {
            deleteStops(pending);
            deleteStops(result);
            return NULL;
        }

        if (bestPrev == NULL)
            pending = best->next;
        else
            bestPrev->next = best->next;

        best->next = NULL;
        if (result == NULL)
            result = best;
        else
            resultTail->next = best;
        resultTail = best;
        current = best->locationID;
    }
    return result;
}

// ---------- trips ----------

// adds whole units in visiting order until the next unit would exceed capacity
bool AssignmentEngine::buildTrips(PickingPlan* plan, PickingStop* sequence, Robot* robot, string& reason) {
    double cap = robot->getCapacity();
    plan->trips = NULL;
    plan->tripCount = 0;

    Trip* last = NULL;
    Trip* t = NULL;
    PickingStop* lastStop = NULL;

    PickingStop* s = sequence;
    while (s != NULL) {
        PickingStop* tripStop = NULL;

        PlannedItem* item = s->items;
        while (item != NULL) {
            int left = item->quantity;
            while (left > 0) {
                if (t == NULL || t->weight + item->unitWeight > cap + 0.0001) {
                    t = new Trip;
                    plan->tripCount++;
                    t->tripNo = plan->tripCount;
                    t->stops = NULL;
                    t->packingDistance = 0;
                    t->weight = 0;
                    t->distance = 0;
                    t->battery = 0;
                    t->done = false;
                    t->next = NULL;
                    if (plan->trips == NULL)
                        plan->trips = t;
                    else
                        last->next = t;
                    last = t;
                    tripStop = NULL;
                    lastStop = NULL;
                }

                if (tripStop == NULL) {
                    tripStop = newStop(s->rackID, s->locationID);
                    if (lastStop == NULL)
                        t->stops = tripStop;
                    else
                        lastStop->next = tripStop;
                    lastStop = tripStop;
                }

                int take = (int)((cap - t->weight) / item->unitWeight + 0.0001);
                if (take > left)
                    take = left;
                if (take <= 0) {
                    reason = "capacity - one unit is heavier than its capacity";
                    return false;
                }

                addItem(tripStop, item->productID, take, item->unitWeight);
                t->weight += take * item->unitWeight;
                left -= take;
            }
            item = item->next;
        }
        s = s->next;
    }
    return plan->trips != NULL;
}

// ---------- distance and battery ----------

// leg by leg: start -> racks -> nearest packing station
bool AssignmentEngine::calculateTripCost(Trip* trip, Robot* robot, string start) {
    trip->startLocation = start;
    trip->distance = 0;
    trip->battery = 0;
    double carried = 0;
    string current = start;

    PickingStop* s = trip->stops;
    while (s != NULL) {
        Route route;
        if (!graph->findShortestRoute(current, s->locationID, route))
            return false;

        s->route = route.toString();
        s->legDistance = route.totalDistance;
        trip->distance += route.totalDistance;
        trip->battery += robot->legConsumption(route.totalDistance, carried);

        carried += s->weight;
        current = s->locationID;
        s = s->next;
    }

    Route route;
    if (!graph->getNearestPackingStation(current, trip->packingStation, route))
        return false;

    trip->packingRoute = route.toString();
    trip->packingDistance = route.totalDistance;
    trip->distance += route.totalDistance;
    trip->battery += robot->legConsumption(route.totalDistance, carried);
    return true;
}

int AssignmentEngine::calculatePlanDistance(PickingPlan* plan) {
    int total = 0;
    Trip* t = plan->trips;
    while (t != NULL) {
        total += t->distance;
        t = t->next;
    }
    return total;
}

double AssignmentEngine::calculateBatteryConsumption(PickingPlan* plan) {
    double total = 0;
    Trip* t = plan->trips;
    while (t != NULL) {
        total += t->battery;
        t = t->next;
    }
    return total;
}

// ---------- plan for one robot ----------

PickingPlan* AssignmentEngine::generatePlan(string orderID, Robot* robot, string& reason) {
    double totalWeight, heaviestUnit;
    if (!getOrderWeights(orderID, totalWeight, heaviestUnit)) {
        reason = "order has nothing left to deliver";
        return NULL;
    }
    if (!checkEligibility(robot, totalWeight, heaviestUnit, reason))
        return NULL;

    PickingPlan* plan = new PickingPlan;
    plan->orderID = orderID;
    plan->robotID = robot->getRobotID();
    plan->allocationCount = 0;
    plan->trips = NULL;
    plan->tripCount = 0;
    plan->totalWeight = 0;
    plan->totalDistance = 0;
    plan->totalBattery = 0;
    plan->next = NULL;

    if (!allocateStock(plan, robot->getLocationID(), reason)) {
        deletePlan(plan);
        return NULL;
    }

    PickingStop* sequence = buildVisitSequence(plan, robot->getLocationID());
    if (sequence == NULL) {
        reason = "racks cannot be reached from " + robot->getLocationID();
        deletePlan(plan);
        return NULL;
    }

    bool ok = buildTrips(plan, sequence, robot, reason);
    deleteStops(sequence);
    if (!ok) {
        deletePlan(plan);
        return NULL;
    }

    string start = robot->getLocationID();
    Trip* t = plan->trips;
    while (t != NULL) {
        if (!calculateTripCost(t, robot, start)) {
            reason = "no open route to a packing station";
            deletePlan(plan);
            return NULL;
        }
        plan->totalWeight += t->weight;
        start = t->packingStation;
        t = t->next;
    }

    plan->totalDistance = calculatePlanDistance(plan);
    plan->totalBattery = calculateBatteryConsumption(plan);

    if (robot->getBattery() < plan->totalBattery + BATTERY_RESERVE) {
        stringstream ss;
        ss << fixed << setprecision(1) << "battery - has " << robot->getBattery() << "%, needs "
           << plan->totalBattery + BATTERY_RESERVE << "% (charging suggested)";
        reason = ss.str();
        deletePlan(plan);
        return NULL;
    }
    return plan;
}

// ---------- robot selection rule ----------

// fewest trips, then smallest distance, then smallest RobotID
Robot* AssignmentEngine::selectBestRobot(string orderID, PickingPlan*& bestPlan) {
    bestPlan = NULL;
    Robot* bestRobot = NULL;

    if (robots->getAvailableRobotCount() == 0) {
        cout << "No available robot." << endl;
        return NULL;
    }

    cout << fixed << setprecision(1);
    cout << "\nChecking robots for order " << orderID << ":" << endl;
    for (int i = 0; i < robots->getRobotCount(); i++) {
        Robot* r = robots->getRobotAt(i);
        string reason;
        PickingPlan* plan = generatePlan(orderID, r, reason);

        if (plan == NULL) {
            cout << "  " << r->getRobotID() << ": rejected - " << reason << endl;
            continue;
        }

        cout << "  " << r->getRobotID() << ": " << plan->tripCount << " trip(s), distance "
             << plan->totalDistance << ", battery " << plan->totalBattery << "%" << endl;

        bool better = false;
        if (bestPlan == NULL)
            better = true;
        else if (plan->tripCount < bestPlan->tripCount)
            better = true;
        else if (plan->tripCount == bestPlan->tripCount && plan->totalDistance < bestPlan->totalDistance)
            better = true;
        else if (plan->tripCount == bestPlan->tripCount && plan->totalDistance == bestPlan->totalDistance &&
                 plan->robotID < bestPlan->robotID)
            better = true;

        if (better) {
            deletePlan(bestPlan);
            bestPlan = plan;
            bestRobot = r;
        } else {
            deletePlan(plan);
        }
    }
    return bestRobot;
}

// ---------- display ----------

void AssignmentEngine::displayPickingPlan(PickingPlan* plan) {
    if (plan == NULL) {
        cout << "No plan to display." << endl;
        return;
    }

    cout << fixed << setprecision(1);
    cout << "\n=====================================" << endl;
    cout << "   PICKING PLAN" << endl;
    cout << "=====================================" << endl;
    cout << "Order ID: " << plan->orderID << endl;
    cout << "Assigned Robot: " << plan->robotID << endl;

    Trip* t = plan->trips;
    while (t != NULL) {
        cout << "\nTrip " << t->tripNo << ":";
        if (t->done)
            cout << " (done)";
        cout << endl;
        cout << "Start: " << t->startLocation << endl;

        PickingStop* s = t->stops;
        while (s != NULL) {
            cout << "\nRoute: " << s->route << " (" << s->legDistance << ")" << endl;
            cout << "Visit Rack " << s->rackID << endl;
            PlannedItem* item = s->items;
            while (item != NULL) {
                cout << "Collect " << item->productID << ": " << item->quantity << " units" << endl;
                item = item->next;
            }
            s = s->next;
        }

        cout << "\nRoute: " << t->packingRoute << " (" << t->packingDistance << ")" << endl;
        cout << "Destination: Packing Station " << t->packingStation << endl;
        cout << "Trip Distance: " << t->distance << " units" << endl;
        cout << "Trip Weight: " << t->weight << " kg" << endl;
        cout << "Trip Battery: " << t->battery << "%" << endl;
        t = t->next;
    }

    cout << "\nTotal Distance: " << plan->totalDistance << " units" << endl;
    cout << "Total Weight: " << plan->totalWeight << " kg" << endl;
    cout << "Estimated Battery Consumption: " << plan->totalBattery << "%" << endl;
    cout << "=====================================" << endl;
}

// ---------- confirm ----------

// reserve all-or-nothing, then order Reserved -> robot Assigned -> order Assigned
bool AssignmentEngine::confirmPlan(PickingPlan* plan) {
    if (inventory->reserveOrder(plan->orderID, plan->allocations, plan->allocationCount) != ResultCode::SUCCESS) {
        cout << "Error: Stock could not be reserved. Nothing was reserved." << endl;
        return false;
    }
    orders->setOrderStatus(plan->orderID, OrderStatus::RESERVED);

    if (!robots->assignRobot(plan->robotID, plan->orderID)) {
        inventory->releaseOrderReservations(plan->orderID);
        orders->setOrderStatus(plan->orderID, OrderStatus::PENDING);
        orders->insertAtQueueFront(plan->orderID);
        return false;
    }
    orders->setOrderStatus(plan->orderID, OrderStatus::ORDER_ASSIGNED);

    plan->next = plans;
    plans = plan;
    planCount++;
    return true;
}

// ---------- main flow ----------

// oldest order first; shortage orders are skipped and keep their place
bool AssignmentEngine::processNextOrder() {
    if (orders->getQueueSize() == 0) {
        cout << "No pending orders." << endl;
        return false;
    }

    for (int i = 0; i < orders->getQueueSize(); i++) {
        string orderID;
        orders->getPendingOrderAt(i, orderID);

        string reason;
        if (!hasEnoughStock(orderID, reason)) {
            cout << "Order " << orderID << " skipped: " << reason << endl;
            continue;
        }

        PickingPlan* plan = NULL;
        Robot* robot = selectBestRobot(orderID, plan);
        if (robot == NULL) {
            cout << "No robot can take order " << orderID << " right now. It stays in the queue." << endl;
            return false;
        }

        displayPickingPlan(plan);

        string choice;
        cout << "Confirm this plan? (y/n): ";
        while (true) {
            if (!(cin >> choice)) {
                deletePlan(plan);
                return false;
            }
            if (choice == "y" || choice == "Y" || choice == "n" || choice == "N")
                break;
            cout << "Please enter y or n: ";
        }

        if (choice == "n" || choice == "N") {
            cout << "Plan discarded. Order stays in the queue." << endl;
            deletePlan(plan);
            return false;
        }

        if (!confirmPlan(plan)) {
            deletePlan(plan);
            return false;
        }
        cout << "Order " << orderID << " assigned to " << robot->getRobotID() << "." << endl;
        return true;
    }

    cout << "No pending order can be processed right now." << endl;
    return false;
}

// ---------- stored plans ----------

PickingPlan* AssignmentEngine::getPlan(string orderID) {
    PickingPlan* cur = plans;
    while (cur != NULL) {
        if (cur->orderID == orderID)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

int AssignmentEngine::getPlanCount() {
    return planCount;
}

PickingPlan* AssignmentEngine::getPlanAt(int index) {
    if (index < 0 || index >= planCount)
        return NULL;
    PickingPlan* cur = plans;
    for (int i = 0; i < index; i++)
        cur = cur->next;
    return cur;
}

bool AssignmentEngine::removePlan(string orderID) {
    PickingPlan* cur = plans;
    PickingPlan* prev = NULL;
    while (cur != NULL) {
        if (cur->orderID == orderID) {
            if (prev == NULL)
                plans = cur->next;
            else
                prev->next = cur->next;
            deletePlan(cur);
            planCount--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}
