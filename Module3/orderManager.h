
#ifndef ORDERMANAGER_H
#define ORDERMANAGER_H

#include "../Common.h"
#include <string>

using namespace std;

class OrderManager
{
private:

    // Each product inside an order
    struct OrderItemNode
    {
        string productID;
        int requiredQuantity;
        int deliveredQuantity;

        OrderItemNode* next;
    };

    // Main order linked list node
    struct OrderNode
    {
        string orderID;
        string customerID;

        OrderStatus status;

        OrderItemNode* itemsHead;
        OrderNode* next;
    };

    struct QueueNode
    {
        OrderNode* order;
        QueueNode* next;
    };

    // Main order list
    OrderNode* head;

    // Pending FIFO queue
    QueueNode* front;
    QueueNode* rear;

    int queueSize;


    // Private helper functions

    OrderNode* findOrder(const string& orderID) const;

    OrderItemNode* findOrderItem(
        OrderNode* order,
        const string& productID
    ) const;

    bool isAlreadyInQueue(const string& orderID) const;

    void destroyOrderItems(OrderItemNode* itemHead);

    void destroyOrders();

    void clearQueue();


public:

    // Constructor and destructor
    OrderManager();

    ~OrderManager();


    // Prevent accidental shallow copying of owned linked lists
    OrderManager(const OrderManager&) = delete;

    OrderManager& operator=(const OrderManager&) = delete;


 

    ResultCode addOrder(
        const string& orderID,
        const string& customerID
    );

    bool searchOrder(const string& orderID) const;

    bool orderExists(const string& orderID) const;


  

    ResultCode addItemToOrder(
        const string& orderID,
        const string& productID,
        int quantity
    );

    int getOrderItemCount(const string& orderID) const;

    bool getOrderItemAt(
        const string& orderID,
        int index,
        string& productID,
        int& requiredQuantity,
        int& deliveredQuantity
    ) const;


    // ----------------------------------
    // ORDER INFORMATION
    // ----------------------------------

    bool getOrderDetails(
        const string& orderID,
        string& customerID,
        OrderStatus& status
    ) const;

    bool getOrderStatus(
        const string& orderID,
        OrderStatus& status
    ) const;


    // ----------------------------------
    // PENDING FIFO QUEUE
    // ----------------------------------

    ResultCode enqueuePendingOrder(const string& orderID);

    bool dequeuePendingOrder(string& orderID);

    bool peekPendingOrder(string& orderID) const;

    bool removeFromQueue(const string& orderID);

    ResultCode insertAtQueueFront(const string& orderID);

    int getQueueSize() const;

    bool getPendingOrderAt(
        int index,
        string& orderID
    ) const;


    // ----------------------------------
    // ORDER STATUS MANAGEMENT
    // ----------------------------------

    ResultCode setOrderStatus(
        const string& orderID,
        OrderStatus newStatus
    );

    ResultCode cancelOrder(const string& orderID);


    // ----------------------------------
    // DELIVERY MANAGEMENT
    // ----------------------------------

    ResultCode updateDeliveredQuantity(
        const string& orderID,
        const string& productID,
        int additionalQuantity
    );

    bool isOrderCompleted(const string& orderID) const;


    // ----------------------------------
    // FILE HANDLING
    // ----------------------------------

    bool loadOrders(
        const string& ordersFilename,
        const string& orderItemsFilename
    );


    // ----------------------------------
    // DISPLAY FUNCTIONS
    // ----------------------------------

    void displayAllOrders() const;

    void displayPendingOrders() const;

    void displayCompletedOrders() const;

};

#endif
