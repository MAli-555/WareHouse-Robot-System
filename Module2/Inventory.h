#ifndef INVENTORY_H
#define INVENTORY_H

#include <iostream>
#include <string>

#include "../Common.h"

using namespace std;

struct StockAllocation
{
    string productID;
    string rackID;
    int quantity;
};

struct RackStockInfo
{
    string rackID;
    int totalQuantity;
    int reservedQuantity;
    int availableQuantity;
};

class Inventory
{
private:
    // struct for storing the reserved quantity of products
    struct ReservationNode
    {
        string orderID;
        int quantity;

        ReservationNode *next;
    };
    // structs for storing the product info in the rack
    struct RackStockNode
    {
        string rackID;

        int totalQuantity;
        int reservedQuantity;

        RackStockNode *next;
        ReservationNode *reservationHead;
    };
    // struct for storing product information
    struct ProductNode
    {
        string productID;
        string name;

        double weight;
        int reorderLevel;
        int height;

        ProductNode *left;
        ProductNode *right;

        RackStockNode *rackHead;
    };

    ProductNode *root;
    ProductNode *searchProductNode(string productID);

    ProductNode *insertAVL(ProductNode *node, ProductNode *newNode);

    ProductNode *deleteAVL(ProductNode *node, string productID);

    ProductNode *rotateLeft(ProductNode *node);

    ProductNode *rotateRight(ProductNode *node);

    int getHeight(ProductNode *node);

    int getBalanceFactor(ProductNode *node);

    void updateHeight(ProductNode *node);

    void destroyAVL(ProductNode *node);

    void destroyRackList(RackStockNode *head);

    void destroyReservationList(ReservationNode *head);
    void releaseReservationsHelper(ProductNode* node, string orderID);


    void displayProductsHelper(ProductNode* node);

    void displayLowStockHelper(ProductNode* node);
    bool hasReservation(ProductNode* node, string orderID);
public:
    Inventory();

    // product Management ftns
    ResultCode insertProduct(string productID, string name, double weight, int reorderLevel);

    bool searchProduct(string productID);


    ResultCode updateProductInfo(string productID, string newName, double newWeight, int newReorderLevel);

    ResultCode deleteProduct(string productID);

    // rack stock management ftns
    ResultCode addRackEntry(string productID, string rackID, int quantity);

    ResultCode updateRackQuantity(string productID, string rackID, int newTotalQuantity);

    ResultCode removeRackEntry(string productID, string rackID);

    int getTotalStock(string productID);

    int getAvailableStock(string productID);

    int getReservedStock(string productID);

    // reservation management ftns

    ResultCode reserveOrder(string orderID, StockAllocation allocations[], int allocationCount);

    ResultCode releaseOrderReservations(string orderID);

    ResultCode consumeReservedStock(string orderID, StockAllocation allocations[], int allocationCount);

    bool validateReservation(string orderID);
    

    // inventory information
    double getProductWeight(string productID);

    bool getRackStockInfo(string productID, string rackID, RackStockInfo &info);

    void displayProducts();

    void displayProductInventory(string productID);

    void displayLowStockProducts();

    // file loading ftns
    bool loadProducts(string filename);

    bool loadInventory(string filename);

    bool validateInventory();

    ~Inventory();
};

#endif