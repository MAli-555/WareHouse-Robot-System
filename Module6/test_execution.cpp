#include <iostream>
#include "executionEngine.h"
using namespace std;

int passed = 0;
int failed = 0;

void check(string testName, bool condition) {
    if (condition) {
        cout << "[PASS] " << testName << endl;
        passed++;
    } else {
        cout << "[FAIL] " << testName << endl;
        failed++;
    }
}

RackStockInfo rackInfo(Inventory& inv, string productID, string rackID) {
    RackStockInfo info;
    info.totalQuantity = -1;
    info.reservedQuantity = -1;
    inv.getRackStockInfo(productID, rackID, info);
    return info;
}

int delivered(OrderManager& orders, string orderID, int index) {
    string productID;
    int required, done;
    orders.getOrderItemAt(orderID, index, productID, required, done);
    return done;
}

OrderStatus statusOf(OrderManager& orders, string orderID) {
    OrderStatus s;
    orders.getOrderStatus(orderID, s);
    return s;
}

bool assign(AssignmentEngine& engine, string orderID) {
    PickingPlan* plan = NULL;
    Robot* r = engine.selectBestRobot(orderID, plan);
    if (r == NULL)
        return false;
    if (!engine.confirmPlan(plan)) {
        engine.deletePlan(plan);
        return false;
    }
    return true;
}

int main() {
    WarehouseGraph graph;
    Inventory inventory;
    OrderManager orders;
    RobotFleet robots;
    AssignmentEngine assignment;
    ExecutionEngine execution;
    assignment.connect(&graph, &inventory, &orders, &robots);
    execution.connect(&graph, &inventory, &orders, &robots, &assignment);

    graph.loadLocations("../Module5/test_locations.txt");
    graph.loadPathways("../Module5/test_pathways.txt");
    graph.loadRacks("../Module5/test_racks.txt");
    inventory.loadProducts("../Module5/test_products.txt");
    inventory.loadInventory("../Module5/test_inventory.txt");
    robots.loadRobots("../Module5/test_robots.txt");

    orders.addOrder("O105", "CU05");
    orders.addItemToOrder("O105", "P01", 5);
    orders.addItemToOrder("O105", "P02", 4);
    orders.addItemToOrder("O105", "P03", 3);
    orders.addOrder("O108", "CU08");
    orders.addItemToOrder("O108", "P04", 3);
    orders.addOrder("O106", "CU06");
    orders.addItemToOrder("O106", "P06", 4);
    orders.enqueuePendingOrder("O105");
    orders.enqueuePendingOrder("O108");
    orders.enqueuePendingOrder("O106");

    cout << "\n===== ONE TRIP ORDER =====\n";
    check("O105 assigned", assign(assignment, "O105"));
    Robot* rb03 = robots.searchRobot("RB03");
    check("Execute O105 trip", execution.executeTrip("O105"));
    check("RK02 total 10 -> 5, reserved 0",
          rackInfo(inventory, "P01", "RK02").totalQuantity == 5 && rackInfo(inventory, "P01", "RK02").reservedQuantity == 0);
    check("O105 Completed", statusOf(orders, "O105") == OrderStatus::COMPLETED);
    check("RB03 released at packing station L13",
          rb03->getStatus() == RobotStatus::AVAILABLE && rb03->getLocationID() == "L13");
    check("RB03 battery went down", rb03->getBattery() < 90);
    check("Plan removed", assignment.getPlan("O105") == NULL);
    check("Executing again fails", !execution.executeTrip("O105"));

    cout << "\n===== MULTI TRIP ORDER (3 x 25 kg) =====\n";
    check("O108 assigned", assign(assignment, "O108"));
    PickingPlan* plan = assignment.getPlan("O108");
    check("RB03 with 3 trips", plan != NULL && plan->robotID == "RB03" && plan->tripCount == 3);
    execution.displayAssignedPlan("O108");

    check("Trip 1 executed", execution.executeTrip("O108"));
    check("O108 Partially Fulfilled, 1 delivered",
          statusOf(orders, "O108") == OrderStatus::PARTIALLY_FULFILLED && delivered(orders, "O108", 0) == 1);
    check("RB03 still assigned", rb03->getStatus() == RobotStatus::ROBOT_ASSIGNED);

    cout << "\n===== BLOCKED PATHWAY: NOTHING CHANGES =====\n";
    double batteryBefore = rb03->getBattery();
    string locationBefore = rb03->getLocationID();
    graph.blockPathway("L10", "L11");
    check("Trip 2 refused", !execution.executeTrip("O108"));
    check("Stock, delivery, battery and location unchanged",
          rackInfo(inventory, "P04", "RK10").totalQuantity == 2 && delivered(orders, "O108", 0) == 1 &&
          rb03->getBattery() == batteryBefore && rb03->getLocationID() == locationBefore);

    check("Recalculate route", execution.recalculateRoute("O108"));
    check("Trip 2 executed on new route", execution.executeTrip("O108"));
    check("2 delivered, RK10 total 1", delivered(orders, "O108", 0) == 2 && rackInfo(inventory, "P04", "RK10").totalQuantity == 1);

    cout << "\n===== LOW BATTERY: NOTHING CHANGES =====\n";
    robots.updateBattery("RB03", 15);
    PickingPlan* p3 = assignment.getPlan("O108");
    string why;
    check("Trip 3 refused for battery", !execution.checkBattery(p3->trips->next->next, rb03, why) && !execution.executeTrip("O108"));
    cout << "  reason: " << why << endl;
    check("Nothing changed", delivered(orders, "O108", 0) == 2 && rackInfo(inventory, "P04", "RK10").reservedQuantity == 1);
    robots.updateBattery("RB03", 80);

    cout << "\n===== RACK UNREACHABLE: CANCEL ASSIGNMENT =====\n";
    graph.blockPathway("L09", "L10");
    check("Recalculate fails", !execution.recalculateRoute("O108"));
    check("Cancel assignment", execution.cancelAssignment("O108"));
    string front;
    orders.peekPendingOrder(front);
    check("O108 Pending at queue front", statusOf(orders, "O108") == OrderStatus::PENDING && front == "O108");
    check("Uncollected reservation released, delivered stays 2",
          rackInfo(inventory, "P04", "RK10").reservedQuantity == 0 && delivered(orders, "O108", 0) == 2);
    check("RB03 free", rb03->getStatus() == RobotStatus::AVAILABLE);
    check("Plan removed", assignment.getPlan("O108") == NULL);

    cout << "\n===== CONSOLE TASK (input: abc, 9, 4, then 1) =====\n";
    check("O106 assigned", assign(assignment, "O106"));
    execution.executePickingTask("O106");
    check("Option 4 keeps the plan", assignment.getPlan("O106") != NULL);
    execution.executePickingTask("O106");
    check("Option 1 completes O106", statusOf(orders, "O106") == OrderStatus::COMPLETED);

    cout << "\n===== ROBOTS =====\n";
    robots.displayAllRobots();

    cout << "\nPassed: " << passed << "   Failed: " << failed << endl;
    return 0;
}
