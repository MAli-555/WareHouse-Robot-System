#include "../Module3/orderManager.h"

// TEMPORARY: these two are declared in orderManager.h but not written yet.
// Delete this file once Subhan adds them to orderManager.cpp.

ResultCode OrderManager::addItemToOrder(const string& orderID, const string& productID, int quantity) {
    if (orderID == "" || productID == "" || quantity <= 0)
        return ResultCode::INVALID_INPUT;

    OrderNode* order = findOrder(orderID);
    if (order == NULL)
        return ResultCode::NOT_FOUND;

    if (findOrderItem(order, productID) != NULL)
        return ResultCode::ALREADY_EXISTS;

    OrderItemNode* item = new OrderItemNode;
    item->productID = productID;
    item->requiredQuantity = quantity;
    item->deliveredQuantity = 0;
    item->next = NULL;

    if (order->itemsHead == NULL) {
        order->itemsHead = item;
    } else {
        OrderItemNode* cur = order->itemsHead;
        while (cur->next != NULL)
            cur = cur->next;
        cur->next = item;
    }
    return ResultCode::SUCCESS;
}

bool OrderManager::getOrderItemAt(const string& orderID, int index, string& productID,
                                  int& requiredQuantity, int& deliveredQuantity) const {
    OrderNode* order = findOrder(orderID);
    if (order == NULL || index < 0)
        return false;

    OrderItemNode* cur = order->itemsHead;
    for (int i = 0; i < index && cur != NULL; i++)
        cur = cur->next;
    if (cur == NULL)
        return false;

    productID = cur->productID;
    requiredQuantity = cur->requiredQuantity;
    deliveredQuantity = cur->deliveredQuantity;
    return true;
}
