#include <iostream>
#include "inventory.h"
#include <fstream>
#include <string>
using namespace std;

int passed = 0;
int failed = 0;

void check(string testName, bool condition)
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
    Inventory inventory;

    cout << "\n===== PRODUCT MANAGEMENT TESTS =====\n";

    // 1. Insert products
    check("Insert P040",
        inventory.insertProduct("P040", "Laptop", 2.5, 10)
        == ResultCode::SUCCESS);

    check("Insert P020",
        inventory.insertProduct("P020", "Keyboard", 0.8, 20)
        == ResultCode::SUCCESS);

    check("Insert P060",
        inventory.insertProduct("P060", "Monitor", 4.5, 5)
        == ResultCode::SUCCESS);

    check("Insert P010",
        inventory.insertProduct("P010", "Mouse", 0.2, 15)
        == ResultCode::SUCCESS);

    check("Insert P030",
        inventory.insertProduct("P030", "Headphones", 0.5, 10)
        == ResultCode::SUCCESS);

    check("Insert P050",
        inventory.insertProduct("P050", "Tablet", 1.2, 8)
        == ResultCode::SUCCESS);

    check("Insert P070",
        inventory.insertProduct("P070", "Printer", 6.0, 4)
        == ResultCode::SUCCESS);

    // 2. Product validation
    check("Reject duplicate product",
        inventory.insertProduct("P040", "Another Laptop", 3.0, 5)
        == ResultCode::ALREADY_EXISTS);

    check("Reject invalid weight",
        inventory.insertProduct("P080", "Camera", -2.0, 5)
        == ResultCode::INVALID_INPUT);

    check("Find existing product",
        inventory.searchProduct("P040"));

    check("Reject missing product",
        !inventory.searchProduct("P999"));

    check("Get correct product weight",
        inventory.getProductWeight("P040") == 2.5);

    check("Reject missing product weight",
        inventory.getProductWeight("P999") == -1.0);

    // 3. Update product information
    check("Update product information",
        inventory.updateProductInfo("P040", "Gaming Laptop", 3.0, 12)
        == ResultCode::SUCCESS);

    check("Reject update of missing product",
        inventory.updateProductInfo("P999", "Unknown", 2.0, 5)
        == ResultCode::NOT_FOUND);


    cout << "\n===== RACK AND STOCK MANAGEMENT TESTS =====\n";

    // 4. Add stock to different racks
    check("Add 100 units to P040 in R001",
        inventory.addRackEntry("P040", "R001", 100)
        == ResultCode::SUCCESS);

    check("Add 50 units to P040 in R002",
        inventory.addRackEntry("P040", "R002", 50)
        == ResultCode::SUCCESS);

    check("Add 80 units to P020 in R003",
        inventory.addRackEntry("P020", "R003", 80)
        == ResultCode::SUCCESS);

    // 5. Check total stock
    check("P040 total stock is 150",
        inventory.getTotalStock("P040") == 150);

    check("P020 total stock is 80",
        inventory.getTotalStock("P020") == 80);

    // 6. Check reserved and available stock
    check("P040 reserved stock is zero",
        inventory.getReservedStock("P040") == 0);

    check("P040 available stock is 150",
        inventory.getAvailableStock("P040") == 150);

    // 7. Update rack quantity
    check("Update R001 quantity to 120",
        inventory.updateRackQuantity("P040", "R001", 120)
        == ResultCode::SUCCESS);

    check("P040 total stock becomes 170",
        inventory.getTotalStock("P040") == 170);

    // 8. Reject invalid quantities
    check("Reject negative rack quantity",
        inventory.addRackEntry("P040", "R004", -10)
        == ResultCode::INVALID_INPUT);

    check("Reject zero rack quantity",
        inventory.addRackEntry("P040", "R004", 0)
        == ResultCode::INVALID_INPUT);

    // 9. Reject missing product/rack operations
    check("Reject rack entry for missing product",
        inventory.addRackEntry("P999", "R001", 10)
        == ResultCode::NOT_FOUND);

    check("Reject update of missing rack",
        inventory.updateRackQuantity("P040", "R999", 20)
        == ResultCode::NOT_FOUND);

    // 10. Rack removal tests
    check("Add rack entry for P060",
        inventory.addRackEntry("P060", "R005", 10)
        == ResultCode::SUCCESS);

    check("Reject removal of rack containing stock",
        inventory.removeRackEntry("P060", "R005")
        == ResultCode::OPERATION_FAILED);

    check("Reject removal of missing rack",
        inventory.removeRackEntry("P040", "R999")
        == ResultCode::NOT_FOUND);


    
cout << "\n===== PRODUCT DELETION TESTS =====\n";

// Use a separate inventory so stock tests remain unaffected
Inventory deletionInventory;

// Build a balanced AVL tree
deletionInventory.insertProduct("P040", "Laptop", 2.5, 10);
deletionInventory.insertProduct("P020", "Keyboard", 0.8, 20);
deletionInventory.insertProduct("P060", "Monitor", 4.5, 5);
deletionInventory.insertProduct("P010", "Mouse", 0.2, 15);
deletionInventory.insertProduct("P030", "Headphones", 0.5, 10);
deletionInventory.insertProduct("P050", "Tablet", 1.2, 8);
deletionInventory.insertProduct("P070", "Printer", 6.0, 4);

// Delete leaf
check("Delete leaf node P010",
    deletionInventory.deleteProduct("P010")
    == ResultCode::SUCCESS);

// Insert P025 to create a one-child deletion case
check("Insert P025",
    deletionInventory.insertProduct("P025", "USB Hub", 0.3, 5)
    == ResultCode::SUCCESS);

check("Delete node with one child P030",
    deletionInventory.deleteProduct("P030")
    == ResultCode::SUCCESS);

// Delete root P040, which has two children
check("Delete node with two children P040",
    deletionInventory.deleteProduct("P040")
    == ResultCode::SUCCESS);

check("Deleted products are no longer searchable",
    !deletionInventory.searchProduct("P010") &&
    !deletionInventory.searchProduct("P030") &&
    !deletionInventory.searchProduct("P040"));

check("Reject deletion of missing product",
    deletionInventory.deleteProduct("P999")
    == ResultCode::NOT_FOUND);

cout << "\n===== INVENTORY FILE LOADING TESTS =====\n";

Inventory stockFileInventory;

// Prepare products
stockFileInventory.insertProduct("P201", "Laptop", 2.5, 10);
stockFileInventory.insertProduct("P202", "Mouse", 0.2, 20);

// Create inventory file
ofstream inventoryFile("test_inventory.txt");

inventoryFile << "P201,R001,100\n";
inventoryFile << "P201,R002,50\n";
inventoryFile << "P202,R003,80\n";

inventoryFile.close();

// Load inventory
check("Load inventory from valid file",
    stockFileInventory.loadInventory("test_inventory.txt"));

check("P201 total stock loaded correctly",
    stockFileInventory.getTotalStock("P201") == 150);

check("P202 total stock loaded correctly",
    stockFileInventory.getTotalStock("P202") == 80);

check("P201 available stock loaded correctly",
    stockFileInventory.getAvailableStock("P201") == 150);

check("Validate inventory after stock loading",
    stockFileInventory.validateInventory());

check("Reject loading from missing inventory file",
    !stockFileInventory.loadInventory("missing_inventory.txt"));    

cout << "\n===== RESERVATION MANAGEMENT TESTS =====\n";

Inventory reservationInventory;

// Prepare products and rack stock
reservationInventory.insertProduct("P040", "Laptop", 2.5, 10);
reservationInventory.insertProduct("P020", "Keyboard", 0.8, 20);

reservationInventory.addRackEntry("P040", "R001", 100);
reservationInventory.addRackEntry("P040", "R002", 50);
reservationInventory.addRackEntry("P020", "R003", 80);


// 1. Successful reservation
StockAllocation order1[] = {
    {"P040", "R001", 30}
};

check("Reserve 30 units for ORDER100",
    reservationInventory.reserveOrder("ORDER100", order1, 1)
    == ResultCode::SUCCESS);

check("Validate ORDER100 reservation",
    reservationInventory.validateReservation("ORDER100"));

check("P040 reserved stock is 30",
    reservationInventory.getReservedStock("P040") == 30);

check("P040 available stock is 120",
    reservationInventory.getAvailableStock("P040") == 120);

check("P040 total stock remains 150",
    reservationInventory.getTotalStock("P040") == 150);


// 2. Global duplicate order reservation
StockAllocation duplicateOrder[] = {
    {"P020", "R003", 10}
};

check("Reject duplicate ORDER100 on another rack",
    reservationInventory.reserveOrder("ORDER100", duplicateOrder, 1)
    == ResultCode::ALREADY_EXISTS);

check("P020 stock remains unchanged after duplicate rejection",
    reservationInventory.getReservedStock("P020") == 0);


// 3. Insufficient stock
StockAllocation insufficientOrder[] = {
    {"P020", "R003", 10},
    {"P040", "R001", 1000}
};

check("Reject reservation with insufficient stock",
    reservationInventory.reserveOrder("ORDER200", insufficientOrder, 2)
    == ResultCode::INSUFFICIENT_STOCK);

check("No partial reservation after failure",
    reservationInventory.getReservedStock("P020") == 0 &&
    reservationInventory.getReservedStock("P040") == 30);


// 4. Invalid reservation input
check("Reject empty order ID",
    reservationInventory.reserveOrder("", order1, 1)
    == ResultCode::INVALID_INPUT);

check("Reject zero allocation count",
    reservationInventory.reserveOrder("ORDER300", order1, 0)
    == ResultCode::INVALID_INPUT);


// 5. Release reservation
check("Release ORDER100 reservations",
    reservationInventory.releaseOrderReservations("ORDER100")
    == ResultCode::SUCCESS);

check("ORDER100 reservation no longer exists",
    !reservationInventory.validateReservation("ORDER100"));

check("P040 reserved stock returns to zero",
    reservationInventory.getReservedStock("P040") == 0);

check("P040 available stock returns to 150",
    reservationInventory.getAvailableStock("P040") == 150);


// 6. Reserve again for consumption tests
StockAllocation order2[] = {
    {"P040", "R001", 40}
};

check("Reserve 40 units for ORDER200",
    reservationInventory.reserveOrder("ORDER200", order2, 1)
    == ResultCode::SUCCESS);


// 7. Partially consume reserved stock
StockAllocation partialConsume[] = {
    {"P040", "R001", 15}
};

check("Consume 15 reserved units",
    reservationInventory.consumeReservedStock(
        "ORDER200", partialConsume, 1)
    == ResultCode::SUCCESS);

check("P040 total stock becomes 135",
    reservationInventory.getTotalStock("P040") == 135);

check("P040 reserved stock becomes 25",
    reservationInventory.getReservedStock("P040") == 25);

check("P040 available stock remains 110",
    reservationInventory.getAvailableStock("P040") == 110);

check("ORDER200 reservation still exists",
    reservationInventory.validateReservation("ORDER200"));


// 8. Consume remaining reservation
StockAllocation remainingConsume[] = {
    {"P040", "R001", 25}
};

check("Consume remaining 25 reserved units",
    reservationInventory.consumeReservedStock(
        "ORDER200", remainingConsume, 1)
    == ResultCode::SUCCESS);

check("P040 total stock becomes 110",
    reservationInventory.getTotalStock("P040") == 110);

check("P040 reserved stock becomes zero",
    reservationInventory.getReservedStock("P040") == 0);

check("ORDER200 reservation no longer exists",
    !reservationInventory.validateReservation("ORDER200"));

cout << "\n===== INVENTORY INFORMATION TESTS =====\n";

Inventory infoInventory;

// Prepare products
infoInventory.insertProduct("P100", "Laptop", 2.5, 20);
infoInventory.insertProduct("P200", "Mouse", 0.2, 15);
infoInventory.insertProduct("P300", "Keyboard", 0.8, 10);

// Add stock
infoInventory.addRackEntry("P100", "R001", 50);
infoInventory.addRackEntry("P100", "R002", 30);
infoInventory.addRackEntry("P200", "R003", 5);
infoInventory.addRackEntry("P300", "R004", 40);


// 1. Rack stock information
RackStockInfo info;

check("Get existing rack stock information",
    infoInventory.getRackStockInfo("P100", "R001", info));

check("Correct rack total quantity",
    info.totalQuantity == 50);

check("Correct rack reserved quantity",
    info.reservedQuantity == 0);

check("Correct rack available quantity",
    info.availableQuantity == 50);

check("Reject missing rack information",
    !infoInventory.getRackStockInfo("P100", "R999", info));

check("Reject missing product rack information",
    !infoInventory.getRackStockInfo("P999", "R001", info));


// 2. Low-stock detection
check("Low-stock product has stock below reorder level",
    infoInventory.getAvailableStock("P200") <
    15);

check("Normal-stock product is above reorder level",
    infoInventory.getAvailableStock("P100") >
    20);


// 3. Product deletion protection
check("Reject deletion of product containing stock",
    infoInventory.deleteProduct("P100")
    == ResultCode::OPERATION_FAILED);


// 4. Rack quantity protection
check("Reject quantity update below reserved quantity",
    infoInventory.addRackEntry("P200", "R003", 0)
    == ResultCode::INVALID_INPUT);


// 5. Inventory validation
check("Validate correctly initialized inventory",
    infoInventory.validateInventory());


// 6. Remove empty rack entry
infoInventory.insertProduct("P400", "USB Cable", 0.1, 5);

check("Add rack entry for empty-rack removal test",
    infoInventory.addRackEntry("P400", "R005", 10)
    == ResultCode::SUCCESS);

check("Update rack quantity to zero",
    infoInventory.updateRackQuantity("P400", "R005", 0)
    == ResultCode::SUCCESS);

check("Remove empty rack entry",
    infoInventory.removeRackEntry("P400", "R005")
    == ResultCode::SUCCESS);

check("Validate inventory after rack removal",
    infoInventory.validateInventory());

cout << "\n===== PRODUCT FILE LOADING TESTS =====\n";

Inventory fileInventory;

// Create test product file
ofstream productFile("test_products.txt");

productFile << "P101,Laptop,2.5,20\n";
productFile << "P102,Mouse,0.2,50\n";
productFile << "P103,Keyboard,0.8,15\n";

productFile.close();

// Load products
check("Load products from valid file",
    fileInventory.loadProducts("test_products.txt"));

check("Find first loaded product",
    fileInventory.searchProduct("P101"));

check("Find second loaded product",
    fileInventory.searchProduct("P102"));

check("Find third loaded product",
    fileInventory.searchProduct("P103"));

check("Correct loaded product weight",
    fileInventory.getProductWeight("P101") == 2.5);

check("Correct loaded product total stock initially zero",
    fileInventory.getTotalStock("P101") == 0);

check("Validate inventory after product loading",
    fileInventory.validateInventory());

check("Reject loading from missing product file",
    !fileInventory.loadProducts("missing_products.txt"));
cout << "\n===== INVALID PRODUCT FILE TESTS =====\n";

Inventory invalidProductInventory;

ofstream badProductFile("test_bad_products.txt");

badProductFile << "P301,USB Cable,0.5,10\n";       // Valid
badProductFile << "P302,Mouse,0.2\n";              // Missing reorder level
badProductFile << "P303,Keyboard,abc,5\n";         // Invalid weight
badProductFile << "P304,Monitor,2.0,xyz\n";        // Invalid reorder level
badProductFile << "P301,Duplicate,1.0,5\n";        // Duplicate ID
badProductFile << "P305,,1.0,5\n";                 // Empty name

badProductFile.close();

check("Reject file containing invalid product records",
    !invalidProductInventory.loadProducts("test_bad_products.txt"));

check("Keep valid product loaded before invalid records",
    invalidProductInventory.searchProduct("P301"));

check("Do not insert product with missing fields",
    !invalidProductInventory.searchProduct("P302"));

check("Do not insert product with invalid weight",
    !invalidProductInventory.searchProduct("P303"));

check("Do not insert product with invalid reorder level",
    !invalidProductInventory.searchProduct("P304"));

check("Reject duplicate product ID",
    invalidProductInventory.searchProduct("P301") &&
    invalidProductInventory.getProductWeight("P301") == 0.5);

check("Reject product with empty name",
    !invalidProductInventory.searchProduct("P305"));

check("Validate inventory after invalid product file",
    invalidProductInventory.validateInventory());

cout << "\n===== INVALID INVENTORY FILE TESTS =====\n";

Inventory invalidStockInventory;

invalidStockInventory.insertProduct("P401", "Laptop", 2.5, 10);
invalidStockInventory.insertProduct("P402", "Mouse", 0.2, 20);

ofstream badInventoryFile("test_bad_inventory.txt");

badInventoryFile << "P401,R001,20\n";     // Valid
badInventoryFile << "P401,R002\n";       // Missing quantity
badInventoryFile << "P401,R003,abc\n";   // Invalid quantity
badInventoryFile << "P401,R004,-5\n";    // Negative quantity
badInventoryFile << "P999,R005,10\n";    // Missing product
badInventoryFile << "P402,R006,0\n";     // Zero quantity

badInventoryFile.close();

check("Reject inventory file containing invalid records",
    !invalidStockInventory.loadInventory("test_bad_inventory.txt"));

check("Load valid inventory record",
    invalidStockInventory.getTotalStock("P401") == 20);

check("Do not load record with missing quantity",
    !invalidStockInventory.getRackStockInfo("P401", "R002", info));

check("Do not load record with invalid quantity",
    !invalidStockInventory.getRackStockInfo("P401", "R003", info));

check("Do not load negative quantity",
    !invalidStockInventory.getRackStockInfo("P401", "R004", info));

check("Missing product was not inserted",
    !invalidStockInventory.searchProduct("P999"));

check("Inventory remains valid after missing product record",
    invalidStockInventory.validateInventory());

check("Do not load zero quantity",
    !invalidStockInventory.getRackStockInfo("P402", "R006", info));

check("Validate inventory after invalid stock file",
    invalidStockInventory.validateInventory());    

    cout << "\n===== TEST SUMMARY =====\n";

    cout << "Passed: " << passed << endl;
    cout << "Failed: " << failed << endl;

    return failed == 0 ? 0 : 1;
}
