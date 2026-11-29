#include "orderManager.h"
#include <iostream>
#include <fstream>
#include <sstream>

using namespace std;

OrderManager::OrderManager()
{
    head = nullptr;

    front = nullptr;
    rear = nullptr;

    queueSize = 0;
}

OrderManager::~OrderManager()
{
    clearQueue();
    destroyOrders();
}

void OrderManager::clearQueue()
{
    QueueNode* current = front;

    while (current != nullptr)
    {
        QueueNode* temp = current;

        current = current->next;

        delete temp;
    }

    front = nullptr;
    rear = nullptr;
    queueSize = 0;
}


void OrderManager::destroyOrderItems(OrderItemNode* itemHead)
{
    OrderItemNode* current = itemHead;

    while (current != nullptr)
    {
        OrderItemNode* temp = current;

        current = current->next;

        delete temp;
    }
}

void OrderManager::destroyOrders()
{
    OrderNode* current = head;

    while (current != nullptr)
    {
        OrderNode* temp = current;

        current = current->next;

        destroyOrderItems(temp->itemsHead);

        delete temp;
    }

    head = nullptr;
}


OrderManager::OrderNode* OrderManager::findOrder(
    const string& orderID
) const
{
    OrderNode* current = head;

    while (current != nullptr)
    {
        if (current->orderID == orderID)
        {
            return current;
        }

        current = current->next;
    }

    return nullptr;
}

// Adds a new customer order to the main order linked list.
ResultCode OrderManager::addOrder(
    const string& orderID,
    const string& customerID
)
{
    if (orderID.empty() || customerID.empty())
        return ResultCode::INVALID_INPUT;

    if (findOrder(orderID) != nullptr)
        return ResultCode::ALREADY_EXISTS;

    OrderNode* newOrder = new OrderNode;

    newOrder->orderID = orderID;
    newOrder->customerID = customerID;
    newOrder->status = OrderStatus::PENDING;

    newOrder->itemsHead = nullptr;
    newOrder->next = nullptr;

    if (head == nullptr)
    {
        head = newOrder;
        return ResultCode::SUCCESS;
    }

    OrderNode* current = head;

    while (current->next != nullptr)
    {
        current = current->next;
    }

    current->next = newOrder;

    return ResultCode::SUCCESS;
}

// Checks whether an order exists in the main order linked list.
bool OrderManager::searchOrder(const string& orderID) const
{
    return findOrder(orderID) != nullptr;
}

// Checks whether an order ID is already registered.
bool OrderManager::orderExists(const string& orderID) const
{
    return findOrder(orderID) != nullptr;
}

// Finds a specific product inside an order's item linked list.
OrderManager::OrderItemNode* OrderManager::findOrderItem(
    OrderNode* order,
    const string& productID
) const
{
    if (order == nullptr)
        return nullptr;

    OrderItemNode* current = order->itemsHead;

    while (current != nullptr)
    {
        if (current->productID == productID)
        {
            return current;
        }

        current = current->next;
    }

    return nullptr;
}

// Checks whether an order is already present in the pending queue.
bool OrderManager::isAlreadyInQueue(const string& orderID) const
{
    QueueNode* current = front;

    while (current != nullptr)
    {
        if (current->order->orderID == orderID)
        {
            return true;
        }

        current = current->next;
    }

    return false;
}

// Adds an existing pending order to the rear of the FIFO queue.
ResultCode OrderManager::enqueuePendingOrder(const string& orderID)
{
    if (orderID.empty())
        return ResultCode::INVALID_INPUT;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return ResultCode::NOT_FOUND;

    if (order->status != OrderStatus::PENDING)
        return ResultCode::OPERATION_FAILED;

    if (isAlreadyInQueue(orderID))
        return ResultCode::ALREADY_EXISTS;

    QueueNode* newNode = new QueueNode;

    newNode->order = order;
    newNode->next = nullptr;

    if (front == nullptr)
    {
        front = newNode;
        rear = newNode;
    }
    else
    {
        rear->next = newNode;
        rear = newNode;
    }

    queueSize++;

    return ResultCode::SUCCESS;
}

// Removes the front order from the pending FIFO queue.
bool OrderManager::dequeuePendingOrder(string& orderID)
{
    if (front == nullptr)
        return false;

    QueueNode* temp = front;

    orderID = temp->order->orderID;

    front = front->next;

    if (front == nullptr)
        rear = nullptr;

    delete temp;

    queueSize--;

    return true;
}

// Returns the front order ID without removing it from the queue.
bool OrderManager::peekPendingOrder(string& orderID) const
{
    if (front == nullptr)
        return false;

    orderID = front->order->orderID;

    return true;
}

// Removes a specific order from anywhere in the pending queue.
bool OrderManager::removeFromQueue(const string& orderID)
{
    if (front == nullptr)
        return false;

    QueueNode* current = front;
    QueueNode* previous = nullptr;

    while (current != nullptr)
    {
        if (current->order->orderID == orderID)
        {
            if (previous == nullptr)
            {
                front = current->next;
            }
            else
            {
                previous->next = current->next;
            }

            if (current == rear)
            {
                rear = previous;
            }

            delete current;
            queueSize--;

            if (front == nullptr)
                rear = nullptr;

            return true;
        }

        previous = current;
        current = current->next;
    }

    return false;
}

// Inserts an existing pending order at the front of the FIFO queue.
ResultCode OrderManager::insertAtQueueFront(const string& orderID)
{
    if (orderID.empty())
        return ResultCode::INVALID_INPUT;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return ResultCode::NOT_FOUND;

    if (order->status != OrderStatus::PENDING)
        return ResultCode::OPERATION_FAILED;

    if (isAlreadyInQueue(orderID))
        return ResultCode::ALREADY_EXISTS;

    QueueNode* newNode = new QueueNode;

    newNode->order = order;
    newNode->next = front;

    front = newNode;

    if (rear == nullptr)
        rear = newNode;

    queueSize++;

    return ResultCode::SUCCESS;
}

// Returns the total number of orders currently waiting in the queue.
int OrderManager::getQueueSize() const
{
    return queueSize;
}

// Returns the order ID at a specific queue index without removing it.
bool OrderManager::getPendingOrderAt(int index, string& orderID) const
{
    if (index < 0 || index >= queueSize)
        return false;

    QueueNode* current = front;

    for (int i = 0; i < index; i++)
    {
        current = current->next;
    }

    orderID = current->order->orderID;

    return true;
}

// Updates the status of an existing order.
ResultCode OrderManager::setOrderStatus(
    const string& orderID, OrderStatus newStatus)
{
    if (orderID.empty())
        return ResultCode::INVALID_INPUT;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return ResultCode::NOT_FOUND;

    if (order->status == OrderStatus::CANCELLED ||
        order->status == OrderStatus::COMPLETED)
    {
        return ResultCode::OPERATION_FAILED;
    }

    order->status = newStatus;

    if (newStatus != OrderStatus::PENDING)
    {
        removeFromQueue(orderID);
    }

    return ResultCode::SUCCESS;
}

// Cancels an existing order and removes it from the pending queue.
ResultCode OrderManager::cancelOrder(const string& orderID)
{
    if (orderID.empty())
        return ResultCode::INVALID_INPUT;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return ResultCode::NOT_FOUND;

    if (order->status == OrderStatus::COMPLETED ||
        order->status == OrderStatus::CANCELLED)
    {
        return ResultCode::OPERATION_FAILED;
    }

    removeFromQueue(orderID);

    order->status = OrderStatus::CANCELLED;

    return ResultCode::SUCCESS;
}

// Updates the delivered quantity of a product in an order.
ResultCode OrderManager::updateDeliveredQuantity(
    const string& orderID,
    const string& productID,
    int additionalQuantity)
{
    if (orderID.empty() || productID.empty() || additionalQuantity <= 0)
        return ResultCode::INVALID_INPUT;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return ResultCode::NOT_FOUND;

    if (order->status == OrderStatus::CANCELLED ||
        order->status == OrderStatus::COMPLETED)
    {
        return ResultCode::OPERATION_FAILED;
    }

    OrderItemNode* item = findOrderItem(order, productID);

    if (item == nullptr)
        return ResultCode::NOT_FOUND;

    if (item->deliveredQuantity + additionalQuantity >
        item->requiredQuantity)
    {
        return ResultCode::OPERATION_FAILED;
    }

    item->deliveredQuantity += additionalQuantity;

    if (isOrderCompleted(orderID))
    {
        order->status = OrderStatus::COMPLETED;
        removeFromQueue(orderID);
    }
    else
    {
        order->status = OrderStatus::PARTIALLY_FULFILLED;
        removeFromQueue(orderID);
    }

    return ResultCode::SUCCESS;
}

// Checks whether all items in an order have been fully delivered.
bool OrderManager::isOrderCompleted(const string& orderID) const
{
    OrderNode* order = findOrder(orderID);

    if (order == nullptr || order->itemsHead == nullptr)
        return false;

    OrderItemNode* current = order->itemsHead;

    while (current != nullptr)
    {
        if (current->deliveredQuantity < current->requiredQuantity)
            return false;

        current = current->next;
    }

    return true;
}

// Retrieves the customer ID and status of an existing order.
bool OrderManager::getOrderDetails(
    const string& orderID,
    string& customerID,
    OrderStatus& status) const
{
    if (orderID.empty())
        return false;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return false;

    customerID = order->customerID;
    status = order->status;

    return true;
}

// Retrieves the current status of an existing order.
bool OrderManager::getOrderStatus(
    const string& orderID,
    OrderStatus& status) const
{
    if (orderID.empty())
        return false;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return false;

    status = order->status;

    return true;
}
// Returns the number of different products in an order.
int OrderManager::getOrderItemCount(const string& orderID) const
{
    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return -1;

    int count = 0;

    OrderItemNode* current = order->itemsHead;

    while (current != nullptr)
    {
        count++;
        current = current->next;
    }

    return count;
}

// Adds a product to an existing pending order.
ResultCode OrderManager::addItemToOrder(
    const string& orderID,
    const string& productID,
    int quantity)
{
    if (orderID.empty() || productID.empty() || quantity <= 0)
        return ResultCode::INVALID_INPUT;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return ResultCode::NOT_FOUND;

    if (order->status != OrderStatus::PENDING)
        return ResultCode::OPERATION_FAILED;

    // Check whether this product already exists in the order.
    OrderItemNode* existingItem = findOrderItem(order, productID);

    if (existingItem != nullptr)
    {
        existingItem->requiredQuantity += quantity;
        return ResultCode::SUCCESS;
    }

    // Create a new order item.
    OrderItemNode* newItem = new OrderItemNode;

    newItem->productID = productID;
    newItem->requiredQuantity = quantity;
    newItem->deliveredQuantity = 0;
    newItem->next = nullptr;

    // Insert at the end of the orders item list.
    if (order->itemsHead == nullptr)
    {
        order->itemsHead = newItem;
    }
    else
    {
        OrderItemNode* current = order->itemsHead;

        while (current->next != nullptr)
        {
            current = current->next;
        }

        current->next = newItem;
    }

    return ResultCode::SUCCESS;
}

// Retrieves product details at a specific index in an order.
bool OrderManager::getOrderItemAt(
    const string& orderID,
    int index,
    string& productID,
    int& requiredQuantity,
    int& deliveredQuantity) const
{
    if (index < 0)
        return false;

    OrderNode* order = findOrder(orderID);

    if (order == nullptr)
        return false;

    OrderItemNode* current = order->itemsHead;

    int count = 0;

    while (current != nullptr)
    {
        if (count == index)
        {
            productID = current->productID;
            requiredQuantity = current->requiredQuantity;
            deliveredQuantity = current->deliveredQuantity;

            return true;
        }

        current = current->next;
        count++;
    }

    return false;
}

// Loads orders and their items from two text files.
bool OrderManager::loadOrders(
    const string& ordersFilename,
    const string& orderItemsFilename)
{
    ifstream ordersFile(ordersFilename);
    ifstream itemsFile(orderItemsFilename);

    if (!ordersFile.is_open() || !itemsFile.is_open())
        return false;

    string line;

    // Load all orders first.
    while (getline(ordersFile, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);

        string orderID, customerID, extra;

        if (!getline(ss, orderID, '|') ||
            !getline(ss, customerID, '|'))
        {
            return false;
        }

        if (getline(ss, extra, '|'))
            return false;

        if (orderID.empty() || customerID.empty())
            return false;

        if (addOrder(orderID, customerID) != ResultCode::SUCCESS)
            return false;

        if (enqueuePendingOrder(orderID) != ResultCode::SUCCESS)
            return false;
    }

    // Load items belonging to the previously loaded orders.
    while (getline(itemsFile, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);

        string orderID, productID, quantityString, extra;

        if (!getline(ss, orderID, '|') ||
            !getline(ss, productID, '|') ||
            !getline(ss, quantityString, '|'))
        {
            return false;
        }

        if (getline(ss, extra, '|'))
            return false;

        if (orderID.empty() || productID.empty() ||
            quantityString.empty())
        {
            return false;
        }

        int quantity;

        try
        {
            size_t position;
            quantity = stoi(quantityString, &position);

            if (position != quantityString.length() || quantity <= 0)
                return false;
        }
        catch (...)
        {
            return false;
        }

        if (addItemToOrder(orderID, productID, quantity)
            != ResultCode::SUCCESS)
        {
            return false;
        }
    }

    return true;
}

// Displays all orders and their item details.
void OrderManager::displayAllOrders() const
{
    if (head == nullptr)
    {
        cout << "No orders available." << endl;
        return;
    }

    OrderNode* current = head;

    while (current != nullptr)
    {
        cout << "\n==================================" << endl;
        cout << "Order ID: " << current->orderID << endl;
        cout << "Customer ID: " << current->customerID << endl;

        cout << "Status: ";

        switch (current->status)
        {
            case OrderStatus::PENDING:
                cout << "PENDING";
                break;

            case OrderStatus::RESERVED:
                cout << "RESERVED";
                break;

            case OrderStatus::ORDER_ASSIGNED:
                cout << "ASSIGNED";
                break;

            case OrderStatus::PARTIALLY_FULFILLED:
                cout << "PARTIALLY FULFILLED";
                break;

            case OrderStatus::COMPLETED:
                cout << "COMPLETED";
                break;

            case OrderStatus::CANCELLED:
                cout << "CANCELLED";
                break;
        }

        cout << endl<<"Order Items:" << endl;

        if (current->itemsHead == nullptr)
        {
            cout << "No items in this order." << endl;
        }
        else
        {
            OrderItemNode* item = current->itemsHead;

            while (item != nullptr)
            {
                cout << "Product ID: " << item->productID
                     << " | Required: " << item->requiredQuantity
                     << " | Delivered: " << item->deliveredQuantity
                     << endl;

                item = item->next;
            }
        }

        current = current->next;
    }

    cout << endl<<"==================================" << endl;
}

// Displays all orders that are currently pending.
void OrderManager::displayPendingOrders() const
{
    OrderNode* current = head;

    bool found = false;

    while (current != nullptr)
    {
        if (current->status == OrderStatus::PENDING)
        {
            found = true;

            cout << "\n==================================" << endl;
            cout << "Order ID: " << current->orderID << endl;
            cout << "Customer ID: " << current->customerID << endl;
            cout << "Status: PENDING" << endl;

            cout << "Order Items:" << endl;

            if (current->itemsHead == nullptr)
            {
                cout << "No items in this order." << endl;
            }
            else
            {
                OrderItemNode* item = current->itemsHead;

                while (item != nullptr)
                {
                    cout << "Product ID: " << item->productID
                         << " | Required: " << item->requiredQuantity
                         << " | Delivered: " << item->deliveredQuantity
                         << endl;

                    item = item->next;
                }
            }
        }

        current = current->next;
    }

    if (!found)
    {
        cout << "No pending orders available." << endl;
    }

    cout << endl<<"==================================" << endl;
}

// Displays all orders that have been completed.
void OrderManager::displayCompletedOrders() const
{
    OrderNode* current = head;

    bool found = false;

    while (current != nullptr)
    {
        if (current->status == OrderStatus::COMPLETED)
        {
            found = true;

            cout << "\n==================================" << endl;
            cout << "Order ID: " << current->orderID << endl;
            cout << "Customer ID: " << current->customerID << endl;
            cout << "Status: COMPLETED" << endl;

            cout << "Order Items:" << endl;

            OrderItemNode* item = current->itemsHead;

            while (item != nullptr)
            {
                cout << "Product ID: " << item->productID
                     << " | Required: " << item->requiredQuantity
                     << " | Delivered: " << item->deliveredQuantity
                     << endl;

                item = item->next;
            }
        }

        current = current->next;
    }

    if (!found)
    {
        cout << "No completed orders available." << endl;
    }

    cout << "\n==================================" << endl;
}