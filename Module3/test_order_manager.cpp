
#include "OrderManager.h"
#include <iostream>
using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, string testName)
{
    if (condition)
    {
        cout << "[PASS] " << testName << endl;
        passed++;
    }
    else
    {
        cout << "[FAIL] " << testName << endl;
        failed++;
    }
}

int main()
{
    OrderManager manager;

    cout << "\n===== ORDER CREATION TESTS =====\n";

    // Test 1
    check(manager.addOrder("O001", "C001") == ResultCode::SUCCESS,
          "Add first order");

    // Test 2
    check(manager.addOrder("O002", "C002") == ResultCode::SUCCESS,
          "Add second order");

    // Test 3
    check(manager.searchOrder("O001"),
          "Search existing order");

    // Test 4
    check(!manager.searchOrder("O999"),
          "Reject search for missing order");

    // Test 5
    check(manager.addOrder("O001", "C003") == ResultCode::ALREADY_EXISTS,
          "Reject duplicate order ID");

    // Test 6
    check(manager.addOrder("", "C003") == ResultCode::INVALID_INPUT,
          "Reject empty order ID");

    // Test 7
    check(manager.addOrder("O003", "") == ResultCode::INVALID_INPUT,
          "Reject empty customer ID");

    // Test 8
    check(manager.orderExists("O002"),
          "Verify existing order");

    // Test 9
    check(!manager.orderExists("O999"),
          "Verify missing order");


    cout << "\n===== ORDER ITEM TESTS =====\n";

    // Test 10
    check(manager.addItemToOrder("O001", "P001", 5)
          == ResultCode::SUCCESS,
          "Add first product to order");

    // Test 11
    check(manager.addItemToOrder("O001", "P002", 3)
          == ResultCode::SUCCESS,
          "Add second product to order");

    // Test 12
    check(manager.addItemToOrder("O001", "P001", 4)
          == ResultCode::SUCCESS,
          "Add duplicate product");

    // Test 13
    check(manager.getOrderItemCount("O001") == 2,
          "Verify product count after duplicate addition");

    // Test 14
    check(manager.addItemToOrder("O001", "P003", 0)
          == ResultCode::INVALID_INPUT,
          "Reject zero quantity");

    // Test 15
    check(manager.addItemToOrder("O001", "P003", -2)
          == ResultCode::INVALID_INPUT,
          "Reject negative quantity");

    // Test 16
    check(manager.addItemToOrder("O999", "P001", 2)
          == ResultCode::NOT_FOUND,
          "Reject item addition to missing order");

    // Test 17
    check(manager.addItemToOrder("O001", "", 2)
          == ResultCode::INVALID_INPUT,
          "Reject empty product ID");

    // Test 18
    check(manager.getOrderItemCount("O002") == 0,
          "Verify empty order has zero items");

    // Test 19
    check(manager.getOrderItemCount("O999") == -1,
          "Reject item count for missing order");


    cout << "\n===== QUEUE SETUP =====\n";

    // Test 20
    check(manager.addOrder("O003", "C003") == ResultCode::SUCCESS,
          "Create third order for queue tests");


    cout << "\n===== PENDING QUEUE TESTS =====\n";

    string orderID;

    // Test 21
    check(manager.enqueuePendingOrder("O001") == ResultCode::SUCCESS,
          "Enqueue first order");

    // Test 22
    check(manager.enqueuePendingOrder("O002") == ResultCode::SUCCESS,
          "Enqueue second order");

    // Test 23
    check(manager.enqueuePendingOrder("O001") == ResultCode::ALREADY_EXISTS,
          "Reject duplicate enqueue");

    // Test 24
    check(manager.getQueueSize() == 2,
          "Verify queue size");

    // Test 25
    bool peekResult = manager.peekPendingOrder(orderID);
    check(peekResult && orderID == "O001",
          "Peek front order without removing");

    // Test 26
    check(manager.getQueueSize() == 2,
          "Verify peek does not modify queue");

    // Test 27
    check(manager.getPendingOrderAt(1, orderID) && orderID == "O002",
          "Retrieve order at index 1");

    // Test 28
    check(!manager.getPendingOrderAt(2, orderID),
          "Reject invalid queue index");

    // Test 29
    check(manager.insertAtQueueFront("O003") == ResultCode::SUCCESS,
          "Insert existing pending order at front");

    // Test 30
    check(manager.peekPendingOrder(orderID) && orderID == "O003",
          "Verify front insertion");

    // Test 31
    check(manager.removeFromQueue("O001"),
          "Remove middle order");

    // Test 32
    check(manager.getQueueSize() == 2,
          "Verify queue size after removal");

    // Test 33
    check(manager.dequeuePendingOrder(orderID) && orderID == "O003",
          "Dequeue front order");

    // Test 34
    check(manager.dequeuePendingOrder(orderID) && orderID == "O002",
          "Verify FIFO order");

    // Test 35
    check(manager.getQueueSize() == 0,
          "Verify empty queue");

    // Test 36
    check(!manager.dequeuePendingOrder(orderID),
          "Reject dequeue from empty queue");

    // Test 37
    check(!manager.peekPendingOrder(orderID),
          "Reject peek from empty queue");

    // Test 38
    check(!manager.removeFromQueue("O001"),
          "Reject removal from empty queue");


    cout << "\n===== TEST SUMMARY =====\n";
    cout << "Passed: " << passed << endl;
    cout << "Failed: " << failed << endl;

    return failed == 0 ? 0 : 1;
}
