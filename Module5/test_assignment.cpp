#include <iostream>
#include "assignmentEngine.h"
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

int reservedIn(Inventory& inv, string productID, string rackID) {
    RackStockInfo info;
    if (!inv.getRackStockInfo(productID, rackID, info))
        return -1;
    return info.reservedQuantity;
}

int main() {
    WarehouseGraph graph;
    Inventory inventory;
    OrderManager orders;
    RobotFleet robots;
    AssignmentEngine engine;
    engine.connect(&graph, &inventory, &orders, &robots);

    cout << "\n===== LOADING DATA =====\n";
    check("Load locations", graph.loadLocations("test_locations.txt"));
    check("Load pathways", graph.loadPathways("test_pathways.txt"));
    check("Load racks", graph.loadRacks("test_racks.txt"));
    check("Load products", inventory.loadProducts("test_products.txt"));
    check("Load inventory", inventory.loadInventory("test_inventory.txt"));
    check("Load robots", robots.loadRobots("test_robots.txt"));

    // reserved stock from an older order, like the PDF table (RK01: 3, RK07: 5)
    StockAllocation old[2];
    old[0].productID = "P101"; old[0].rackID = "RK01"; old[0].quantity = 3;
    old[1].productID = "P101"; old[1].rackID = "RK07"; old[1].quantity = 5;
    orders.addOrder("O900", "CU99");
    inventory.reserveOrder("O900", old, 2);

    orders.addOrder("O101", "CU01");
    orders.addItemToOrder("O101", "P101", 18);
    orders.addOrder("O102", "CU02");
    orders.addItemToOrder("O102", "P101", 100);
    orders.addOrder("O105", "CU05");
    orders.addItemToOrder("O105", "P01", 5);
    orders.addItemToOrder("O105", "P02", 4);
    orders.addItemToOrder("O105", "P03", 3);
    orders.addOrder("O106", "CU06");
    orders.addItemToOrder("O106", "P06", 4);
    orders.addOrder("O107", "CU07");
    orders.addItemToOrder("O107", "P05", 1);
    orders.enqueuePendingOrder("O101");
    orders.enqueuePendingOrder("O102");
    orders.enqueuePendingOrder("O105");
    orders.enqueuePendingOrder("O106");
    orders.enqueuePendingOrder("O107");

    cout << "\n===== RACK ALLOCATION (PDF example) =====\n";
    string reason;
    PickingPlan* plan = engine.generatePlan("O101", robots.searchRobot("RB02"), reason);
    check("Plan made for O101 with RB02", plan != NULL);
    if (plan != NULL) {
        check("Allocation is RK01: 7, RK04: 8, RK07: 3",
              plan->allocationCount == 3 &&
              plan->allocations[0].rackID == "RK01" && plan->allocations[0].quantity == 7 &&
              plan->allocations[1].rackID == "RK04" && plan->allocations[1].quantity == 8 &&
              plan->allocations[2].rackID == "RK07" && plan->allocations[2].quantity == 3);
    }
    engine.deletePlan(plan);

    cout << "\n===== TRIPS PER ROBOT (PDF O105 example, 23 kg) =====\n";
    plan = engine.generatePlan("O105", robots.searchRobot("RB01"), reason);
    check("RB01 (10 kg) needs 3 trips", plan != NULL && plan->tripCount == 3);
    engine.deletePlan(plan);
    plan = engine.generatePlan("O105", robots.searchRobot("RB02"), reason);
    check("RB02 (20 kg) needs 2 trips", plan != NULL && plan->tripCount == 2);
    engine.deletePlan(plan);
    plan = engine.generatePlan("O105", robots.searchRobot("RB03"), reason);
    check("RB03 (30 kg) needs 1 trip", plan != NULL && plan->tripCount == 1);
    engine.deletePlan(plan);

    PickingPlan* best = NULL;
    Robot* chosen = engine.selectBestRobot("O105", best);
    check("RB03 selected (fewest trips)", chosen != NULL && chosen->getRobotID() == "RB03");
    engine.displayPickingPlan(best);
    engine.deletePlan(best);

    cout << "\n===== ELIGIBILITY AND BATTERY =====\n";
    plan = engine.generatePlan("O106", robots.searchRobot("RB03"), reason);
    check("HeavyDuty rejected for a 2 kg order", plan == NULL);
    cout << "  reason: " << reason << endl;
    engine.deletePlan(plan);
    plan = engine.generatePlan("O107", robots.searchRobot("RB01"), reason);
    check("Picker rejected for a 6 kg unit", plan == NULL);
    cout << "  reason: " << reason << endl;
    engine.deletePlan(plan);
    plan = engine.generatePlan("O106", robots.searchRobot("RB04"), reason);
    check("Robot needing charge rejected", plan == NULL);
    cout << "  reason: " << reason << endl;
    engine.deletePlan(plan);
    plan = engine.generatePlan("O105", robots.searchRobot("RB05"), reason);
    check("Low battery rejected with charging suggestion", plan == NULL && reason.find("battery") == 0);
    cout << "  reason: " << reason << endl;
    engine.deletePlan(plan);

    Robot* heavy = robots.searchRobot("RB03");
    double use = heavy->legConsumption(28, 23);
    check("Formula: 28 units, 23 of 30 kg on HeavyDuty is about 13.5%", use > 13.5 && use < 13.6);

    cout << "\n===== PROCESS NEXT ORDER 1 (type y) =====\n";
    engine.processNextOrder();
    OrderStatus status;
    orders.getOrderStatus("O101", status);
    check("O101 is Assigned", status == OrderStatus::ORDER_ASSIGNED);
    check("Reserved after: RK01 10, RK04 8, RK07 8",
          reservedIn(inventory, "P101", "RK01") == 10 && reservedIn(inventory, "P101", "RK04") == 8 &&
          reservedIn(inventory, "P101", "RK07") == 8);
    check("RB02 assigned to O101 (tie on trips and distance, smaller ID)",
          robots.searchRobot("RB02")->getAssignedOrderID() == "O101");
    check("4 orders left in queue", orders.getQueueSize() == 4);

    cout << "\n===== PROCESS NEXT ORDER 2 (type y) =====\n";
    engine.processNextOrder();
    string front;
    orders.peekPendingOrder(front);
    check("O102 skipped for shortage and still at the front", front == "O102");
    orders.getOrderStatus("O105", status);
    check("O105 is Assigned", status == OrderStatus::ORDER_ASSIGNED);
    check("2 plans stored", engine.getPlanCount() == 2);

    cout << "\n===== ROBOTS =====\n";
    robots.displayAllRobots();

    cout << "\nPassed: " << passed << "   Failed: " << failed << endl;
    return 0;
}
