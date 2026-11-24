#include"Inventory.h"
#include <algorithm>
#include <fstream>
#include <sstream>
using namespace  std;

Inventory::Inventory():root(nullptr){
    
};

Inventory::~Inventory()
{
    destroyAVL(root);
    root = nullptr;
}
//ftn to delete every reservation node in linked list
void Inventory::destroyReservationList(ReservationNode* head)
{
    ReservationNode* current = head;

    while (current != nullptr)
    {
        ReservationNode* temp = current;
        current = current->next;
        delete temp;
    }
}
bool Inventory::validateReservation(string orderID)
{
    if (orderID.empty())
        return false;

    return hasReservation(root, orderID);
}

//deletes the entire linked list of rack entries belonging to one product.
void Inventory::destroyRackList(RackStockNode* head)
{
    RackStockNode* current = head;

    while (current != nullptr)
    {
        RackStockNode* temp = current;
        current = current->next;

        destroyReservationList(temp->reservationHead);

        delete temp;
    }
}
// ftn to delet the compleete avl tree
void Inventory::destroyAVL(ProductNode* node)
{
    if (node == nullptr)
    {
        return;
    }

    destroyAVL(node->left);
    destroyAVL(node->right);

    destroyRackList(node->rackHead);

    delete node;
}

//ftn for returning the heright of avl tree

int Inventory::getHeight(ProductNode* node)
{
    if (node == nullptr)
    {
        return -1;
    }

    return node->height;
}

// it calculate the balance factor of each node

int Inventory::getBalanceFactor(ProductNode* node)
{
    if (node == nullptr)
    {
        return 0;
    }

    return getHeight(node->left) - getHeight(node->right);
}

// it recalculate and update the hright of avl tree

void Inventory::updateHeight(ProductNode* node)
{
    if (node == nullptr)
    {
        return;
    }

    node->height = 1 + max(getHeight(node->left), getHeight(node->right));
}

Inventory::ProductNode* Inventory::rotateRight(ProductNode* node)
{
    ProductNode* newRoot = node->left;
    ProductNode* transferredSubtree = newRoot->right;

    // Perform rotation
    newRoot->right = node;
    node->left = transferredSubtree;

    // Update heights
    updateHeight(node);
    updateHeight(newRoot);

    return newRoot;
}

Inventory::ProductNode* Inventory::rotateLeft(ProductNode* node)
{
    ProductNode* newRoot = node->right;
    ProductNode* transferredSubtree = newRoot->left;

    // Perform rotation
    newRoot->left = node;
    node->right = transferredSubtree;

    // Update heights
    updateHeight(node);
    updateHeight(newRoot);

    return newRoot;
}
//searches the AVL tree using productID and returns the actual product node if found.
Inventory::ProductNode* Inventory::searchProductNode(string productID)
{
    ProductNode* current = root;

    while (current != nullptr)
    {
        if (productID == current->productID)
        {
            return current;
        }
        else if (productID < current->productID)
        {
            current = current->left;
        }
        else
        {
            current = current->right;
        }
    }

    return nullptr;
}
//inserting product 
ResultCode Inventory::insertProduct(string productID, string name, double weight, int reorderLevel)
{
    // Validate input
    if (productID.empty() || name.empty() || weight <= 0 || reorderLevel < 0)
    {
        return ResultCode::INVALID_INPUT;
    }

    // Check whether product already exists
    if (searchProductNode(productID) != nullptr)
    {
        return ResultCode::ALREADY_EXISTS;
    }

    // Create new product node
    ProductNode* newNode = new ProductNode;

    newNode->productID = productID;
    newNode->name = name;
    newNode->weight = weight;
    newNode->reorderLevel = reorderLevel;

    newNode->height = 0;
    newNode->left = nullptr;
    newNode->right = nullptr;
    newNode->rackHead = nullptr;

    // Insert into AVL tree
    root = insertAVL(root, newNode);

    return ResultCode::SUCCESS;
}


Inventory::ProductNode* Inventory::insertAVL(ProductNode* node, ProductNode* newNode)
{
    // 1. Normal BST insertion
    if (node == nullptr)
    {
        return newNode;
    }

    if (newNode->productID < node->productID)
    {
        node->left = insertAVL(node->left, newNode);
    }
    else if (newNode->productID > node->productID)
    {
        node->right = insertAVL(node->right, newNode);
    }
    else
    {
        return node;
    }

    // 2. Update height
    updateHeight(node);

    // 3. Calculate balance factor
    int balance = getBalanceFactor(node);

    // 4. Handle four AVL imbalance cases

    // LL Case
    if (balance > 1 && newNode->productID < node->left->productID)
    {
        return rotateRight(node);
    }

    // RR Case
    if (balance < -1 && newNode->productID > node->right->productID)
    {
        return rotateLeft(node);
    }

    // LR Case
    if (balance > 1 && newNode->productID > node->left->productID)
    {
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }

    // RL Case
    if (balance < -1 && newNode->productID < node->right->productID)
    {
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    // 5. Return unchanged root
    return node;
}

bool Inventory::searchProduct(string productID)
{
    return searchProductNode(productID) != nullptr;
}


int Inventory::getTotalStock(string productID)
{
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return -1;
    }

    int total = 0;

    RackStockNode* current = product->rackHead;

    while (current != nullptr)
    {
        total += current->totalQuantity;
        current = current->next;
    }

    return total;
}

int Inventory::getReservedStock(string productID)
{
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return -1;
    }

    int totalReserved = 0;

    RackStockNode* current = product->rackHead;

    while (current != nullptr)
    {
        totalReserved += current->reservedQuantity;
        current = current->next;
    }

    return totalReserved;
}
// return the avialble stocks 

int Inventory::getAvailableStock(string productID)
{
    int total = getTotalStock(productID);

    if (total == -1)
    {
        return -1;
    }

    int reserved = getReservedStock(productID);

    return total - reserved;
}

ResultCode Inventory::addRackEntry(string productID, string rackID, int quantity)
{
    // 1. Validate input
    if (productID.empty() || rackID.empty() || quantity <= 0)
    {
        return ResultCode::INVALID_INPUT;
    }

    // 2. Find product
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return ResultCode::NOT_FOUND;
    }

    // 3. Search for existing rack entry
    RackStockNode* current = product->rackHead;

    while (current != nullptr)
    {
        if (current->rackID == rackID)
        {
            current->totalQuantity += quantity;
            return ResultCode::SUCCESS;
        }

        current = current->next;
    }

    // 4. Create new rack entry
    RackStockNode* newNode = new RackStockNode;

    newNode->rackID = rackID;
    newNode->totalQuantity = quantity;
    newNode->reservedQuantity = 0;
    newNode->reservationHead = nullptr;
    newNode->next = product->rackHead;

    // 5. Insert at beginning
    product->rackHead = newNode;

    return ResultCode::SUCCESS;
}

//updating the rack quantity

ResultCode Inventory::updateRackQuantity(string productID, string rackID, int newTotalQuantity)
{
    // 1. Validate input
    if (productID.empty() || rackID.empty() || newTotalQuantity < 0)
    {
        return ResultCode::INVALID_INPUT;
    }

    // 2. Find product
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return ResultCode::NOT_FOUND;
    }

    // 3. Find rack entry
    RackStockNode* current = product->rackHead;

    while (current != nullptr)
    {
        if (current->rackID == rackID)
        {
            // 4. Protect existing reservations
            if (newTotalQuantity < current->reservedQuantity)
            {
                return ResultCode::INSUFFICIENT_STOCK;
            }

            current->totalQuantity = newTotalQuantity;

            return ResultCode::SUCCESS;
        }

        current = current->next;
    }

    return ResultCode::NOT_FOUND;
}

//it remove the entry from the rack
ResultCode Inventory::removeRackEntry(string productID, string rackID)
{
    // 1. Validate input
    if (productID.empty() || rackID.empty())
    {
        return ResultCode::INVALID_INPUT;
    }

    // 2. Find product
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return ResultCode::NOT_FOUND;
    }

    // 3. Find rack entry
    RackStockNode* current = product->rackHead;
    RackStockNode* previous = nullptr;

    while (current != nullptr)
    {
        if (current->rackID == rackID)
        {
            // 4. Check whether rack entry can be removed
            if (current->totalQuantity != 0 ||
                current->reservedQuantity != 0 ||
                current->reservationHead != nullptr)
            {
                return ResultCode::OPERATION_FAILED;
            }

            // 5. Reconnect linked list
            if (previous == nullptr)
            {
                product->rackHead = current->next;
            }
            else
            {
                previous->next = current->next;
            }

            // 6. Delete node
            delete current;

            return ResultCode::SUCCESS;
        }

        previous = current;
        current = current->next;
    }

    return ResultCode::NOT_FOUND;
}
//ftn to get the weight of the product

double Inventory::getProductWeight(string productID)
{
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return -1.0;
    }

    return product->weight;
}

//it gets all info for any product in particular rack

bool Inventory::getRackStockInfo(string productID, string rackID, RackStockInfo &info)
{
    // 1. Find product
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return false;
    }

    // 2. Search for rack entry
    RackStockNode* current = product->rackHead;

    while (current != nullptr)
    {
        if (current->rackID == rackID)
        {
            // 3. Fill the DTO
            info.rackID = current->rackID;
            info.totalQuantity = current->totalQuantity;
            info.reservedQuantity = current->reservedQuantity;
            info.availableQuantity =
                current->totalQuantity - current->reservedQuantity;

            return true;
        }

        current = current->next;
    }

    return false;
}

bool Inventory::hasReservation(ProductNode* node, string orderID)
{
    if (node == nullptr)
        return false;

    // Search all racks belonging to this product
    RackStockNode* rack = node->rackHead;

    while (rack != nullptr)
    {
        ReservationNode* reservation = rack->reservationHead;

        while (reservation != nullptr)
        {
            if (reservation->orderID == orderID)
                return true;

            reservation = reservation->next;
        }

        rack = rack->next;
    }

    // Search the remaining AVL tree
    return hasReservation(node->left, orderID) ||
           hasReservation(node->right, orderID);
}

ResultCode Inventory::reserveOrder(
    string orderID,
    StockAllocation allocations[],
    int allocationCount)
{
    // 1. Validate input
    if (orderID.empty() || allocations == nullptr ||
        allocationCount <= 0)
    {
        return ResultCode::INVALID_INPUT;
    }

    // Check the entire inventory for an existing reservation
if (hasReservation(root, orderID))
{
    return ResultCode::ALREADY_EXISTS;
}

    // 2. Validate every allocation
    for (int i = 0; i < allocationCount; i++)
    {
        if (allocations[i].productID.empty() ||
            allocations[i].rackID.empty() ||
            allocations[i].quantity <= 0)
        {
            return ResultCode::INVALID_INPUT;
        }

        ProductNode* product =
            searchProductNode(allocations[i].productID);

        if (product == nullptr)
        {
            return ResultCode::NOT_FOUND;
        }

        RackStockNode* rack = product->rackHead;

        while (rack != nullptr &&
               rack->rackID != allocations[i].rackID)
        {
            rack = rack->next;
        }

        if (rack == nullptr)
        {
            return ResultCode::NOT_FOUND;
        }

        // Check for an existing reservation by this order
        for (int j = 0; j < i; j++)
        {
            if (allocations[j].productID == allocations[i].productID &&
                allocations[j].rackID == allocations[i].rackID)
            {
                return ResultCode::INVALID_INPUT;
            }
        }

        // Check available stock
        int available =
            rack->totalQuantity - rack->reservedQuantity;

        if (available < allocations[i].quantity)
        {
            return ResultCode::INSUFFICIENT_STOCK;
        }

      
    }

    // 3. All allocations validated: perform reservations
    for (int i = 0; i < allocationCount; i++)
    {
        ProductNode* product =
            searchProductNode(allocations[i].productID);

        RackStockNode* rack = product->rackHead;

        while (rack->rackID != allocations[i].rackID)
        {
            rack = rack->next;
        }

        ReservationNode* newReservation =
            new ReservationNode;

        newReservation->orderID = orderID;
        newReservation->quantity = allocations[i].quantity;

        newReservation->next = rack->reservationHead;
        rack->reservationHead = newReservation;

        rack->reservedQuantity += allocations[i].quantity;
    }

    return ResultCode::SUCCESS;
}


void Inventory::releaseReservationsHelper(ProductNode* node, string orderID)
{
    if (node == nullptr)
    {
        return;
    }

    RackStockNode* rack = node->rackHead;

    while (rack != nullptr)
    {
        ReservationNode* current = rack->reservationHead;
        ReservationNode* previous = nullptr;

        while (current != nullptr)
        {
            if (current->orderID == orderID)
            {
                rack->reservedQuantity -= current->quantity;

                if (previous == nullptr)
                {
                    rack->reservationHead = current->next;
                }
                else
                {
                    previous->next = current->next;
                }

                ReservationNode* temp = current;
                current = current->next;

                delete temp;
            }
            else
            {
                previous = current;
                current = current->next;
            }
        }

        rack = rack->next;
    }

    releaseReservationsHelper(node->left, orderID);
    releaseReservationsHelper(node->right, orderID);
}
//it release all reserve stocks of particular order

ResultCode Inventory::releaseOrderReservations(string orderID)
{
    if (orderID.empty())
    {
        return ResultCode::INVALID_INPUT;
    }

    if (!validateReservation(orderID))
    {
        return ResultCode::NOT_FOUND;
    }

    releaseReservationsHelper(root, orderID);

    return ResultCode::SUCCESS;
}

ResultCode Inventory::consumeReservedStock(
    string orderID,
    StockAllocation allocations[],
    int allocationCount)
{
    // 1. Validate input
    if (orderID.empty() || allocations == nullptr ||
        allocationCount <= 0)
    {
        return ResultCode::INVALID_INPUT;
    }

    // 2. Validate all allocations first
    for (int i = 0; i < allocationCount; i++)
    {
        if (allocations[i].productID.empty() ||
            allocations[i].rackID.empty() ||
            allocations[i].quantity <= 0)
        {
            return ResultCode::INVALID_INPUT;
        }

        // Reject duplicate product-rack allocations
        for (int j = 0; j < i; j++)
        {
            if (allocations[i].productID == allocations[j].productID &&
                allocations[i].rackID == allocations[j].rackID)
            {
                return ResultCode::INVALID_INPUT;
            }
        }

        ProductNode* product =
            searchProductNode(allocations[i].productID);

        if (product == nullptr)
        {
            return ResultCode::NOT_FOUND;
        }

        RackStockNode* rack = product->rackHead;

        while (rack != nullptr &&
               rack->rackID != allocations[i].rackID)
        {
            rack = rack->next;
        }

        if (rack == nullptr)
        {
            return ResultCode::NOT_FOUND;
        }

        // Find this order's reservation
        ReservationNode* reservation = rack->reservationHead;

        while (reservation != nullptr &&
               reservation->orderID != orderID)
        {
            reservation = reservation->next;
        }

        if (reservation == nullptr)
        {
            return ResultCode::NOT_FOUND;
        }

        // Check whether enough quantity is reserved
        if (reservation->quantity < allocations[i].quantity)
        {
            return ResultCode::INSUFFICIENT_STOCK;
        }
    }

    // 3. All allocations validated: consume stock
    for (int i = 0; i < allocationCount; i++)
    {
        ProductNode* product =
            searchProductNode(allocations[i].productID);

        RackStockNode* rack = product->rackHead;

        while (rack->rackID != allocations[i].rackID)
        {
            rack = rack->next;
        }

        ReservationNode* current = rack->reservationHead;
        ReservationNode* previous = nullptr;

        while (current->orderID != orderID)
        {
            previous = current;
            current = current->next;
        }

        // Decrease physical and reserved quantities
        rack->totalQuantity -= allocations[i].quantity;
        rack->reservedQuantity -= allocations[i].quantity;

        // Update reservation quantity
        current->quantity -= allocations[i].quantity;

        // Remove reservation if fully consumed
        if (current->quantity == 0)
        {
            if (previous == nullptr)
            {
                rack->reservationHead = current->next;
            }
            else
            {
                previous->next = current->next;
            }

            delete current;
        }
    }

    return ResultCode::SUCCESS;
}

// updating the infom of product

ResultCode Inventory::updateProductInfo(
    string productID,
    string newName,
    double newWeight,
    int newReorderLevel)
{
    // 1. Validate input
    if (productID.empty() || newName.empty() ||
        newWeight <= 0 || newReorderLevel < 0)
    {
        return ResultCode::INVALID_INPUT;
    }

    // 2. Find product
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return ResultCode::NOT_FOUND;
    }

    // 3. Update product information
    product->name = newName;
    product->weight = newWeight;
    product->reorderLevel = newReorderLevel;

    return ResultCode::SUCCESS;
}
ResultCode Inventory::deleteProduct(string productID)
{
    // 1. Validate input
    if (productID.empty())
    {
        return ResultCode::INVALID_INPUT;
    }

    // 2. Find product
    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        return ResultCode::NOT_FOUND;
    }

    // 3. Check all rack entries
    RackStockNode* current = product->rackHead;

    while (current != nullptr)
    {
        if (current->totalQuantity != 0 ||
            current->reservedQuantity != 0 ||
            current->reservationHead != nullptr)
        {
            return ResultCode::OPERATION_FAILED;
        }

        current = current->next;
    }

    // 4. Delete product from AVL tree
    root = deleteAVL(root, productID);

    return ResultCode::SUCCESS;
}

Inventory::ProductNode* Inventory::deleteAVL(ProductNode* node, string productID)
{
    // 1. Search for the node
    if (node == nullptr)
    {
        return nullptr;
    }

    if (productID < node->productID)
    {
        node->left = deleteAVL(node->left, productID);
    }
    else if (productID > node->productID)
    {
        node->right = deleteAVL(node->right, productID);
    }
    else
    {
        // 2. Node found: handle deletion cases

        // Case 1: No child
        if (node->left == nullptr && node->right == nullptr)
        {
            destroyRackList(node->rackHead);
            node->rackHead = nullptr;
            delete node;
            return nullptr;
        }

        // Case 2: Only right child
        else if (node->left == nullptr)
        {
            ProductNode* temp = node->right;
            destroyRackList(node->rackHead);
            node->rackHead = nullptr;
            delete node;
            return temp;
        }

        // Case 2: Only left child
        else if (node->right == nullptr)
        {
            ProductNode* temp = node->left;
            destroyRackList(node->rackHead);
            node->rackHead = nullptr;
            delete node;
            return temp;
        }

        // Case 3: Two children
        else
        {
            // Find inorder successor
            ProductNode* successor = node->right;

            while (successor->left != nullptr)
            {
                successor = successor->left;
            }

            // Copy successor's product information
            node->productID = successor->productID;
            node->name = successor->name;
            node->weight = successor->weight;
            node->reorderLevel = successor->reorderLevel;
            destroyRackList(node->rackHead);
            node->rackHead = successor->rackHead;
            successor->rackHead = nullptr;
            // Delete successor node
            node->right = deleteAVL(node->right, successor->productID);
        }
    }

    // 3. Update height
    updateHeight(node);

    // 4. Calculate balance factor
    int balance = getBalanceFactor(node);

    // 5. Restore AVL balance

    // LL Case
    if (balance > 1 && getBalanceFactor(node->left) >= 0)
    {
        return rotateRight(node);
    }

    // LR Case
    if (balance > 1 && getBalanceFactor(node->left) < 0)
    {
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }

    // RR Case
    if (balance < -1 && getBalanceFactor(node->right) <= 0)
    {
        return rotateLeft(node);
    }

    // RL Case
    if (balance < -1 && getBalanceFactor(node->right) > 0)
    {
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;
}
void Inventory::displayProductsHelper(ProductNode* node)
{
    if (node == nullptr)
        return;

    displayProductsHelper(node->left);

    cout << "Product ID: " << node->productID << endl;
    cout << "Name: " << node->name << endl;
    cout << "Weight: " << node->weight << endl;
    cout << "Reorder Level: " << node->reorderLevel << endl;
    cout << "-------------------------\n";

    displayProductsHelper(node->right);
}

void Inventory::displayProducts()
{
    if (root == nullptr)
    {
        cout << "Inventory is empty.\n";
        return;
    }

    cout << "\n--- Product Inventory ---\n";

    displayProductsHelper(root);
}

void Inventory::displayProductInventory(string productID)
{
    if (productID.empty())
    {
        cout << "Invalid Product ID.\n";
        return;
    }

    ProductNode* product = searchProductNode(productID);

    if (product == nullptr)
    {
        cout << "Product not found.\n";
        return;
    }

    cout << "\n--- Product Inventory Details ---\n";
    cout << "Product ID: " << product->productID << endl;
    cout << "Name: " << product->name << endl;
    cout << "Weight: " << product->weight << endl;

    RackStockNode* current = product->rackHead;

    if (current == nullptr)
    {
        cout << "No rack entries found for this product.\n";
        return;
    }

    cout << "\nRack-wise Stock:\n";

    while (current != nullptr)
    {
        cout << "Rack ID: " << current->rackID << endl;

        cout << "Total Quantity: " << current->totalQuantity << endl;
        cout << "Reserved Quantity: " << current->reservedQuantity << endl;


        cout << "Available Quantity: "
             << current->totalQuantity - current->reservedQuantity << endl;

        cout << "-------------------------"<<endl;

        current = current->next;
    }

    cout << "Total Stock: " << getTotalStock(productID) << endl;
    cout << "Total Reserved: " << getReservedStock(productID) << endl;

    cout << "Total Available: " << getAvailableStock(productID) << endl;
}
void Inventory::displayLowStockHelper(ProductNode* node)
{
    if (node == nullptr)
        return;

    displayLowStockHelper(node->left);

    int totalStock = getTotalStock(node->productID);
    int availableStock = getAvailableStock(node->productID);

    if (availableStock <= node->reorderLevel)
    {
        cout << "Product ID: " << node->productID << endl;
        cout << "Name: " << node->name << endl;
        cout << "Total Stock: " << totalStock << endl;
        cout << "Available Stock: " << availableStock << endl;
        cout << "Reorder Level: " << node->reorderLevel << endl;
        cout << "-------------------------\n";
    }

    displayLowStockHelper(node->right);
}
void Inventory::displayLowStockProducts()
{
    cout << "\n--- Low Stock Products ---\n";

    if (root == nullptr)
    {
        cout << "Inventory is empty.\n";
        return;
    }

    displayLowStockHelper(root);
}

bool Inventory::loadProducts(string filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        cout << "Unable to open products file.\n";
        return false;
    }

    string line;
    bool success = true;

    while (getline(file, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);

        string productID, name, weightStr, reorderStr;

        if (!getline(ss, productID, ',') ||
            !getline(ss, name, ',') ||
            !getline(ss, weightStr, ',') ||
            !getline(ss, reorderStr))
        {
            success = false;
            continue;
        }

        try
        {
            double weight = stod(weightStr);
            int reorderLevel = stoi(reorderStr);

            ResultCode result = insertProduct(
                productID, name, weight, reorderLevel
            );

            if (result != ResultCode::SUCCESS)
                success = false;
        }
        catch (...)
        {
            success = false;
        }
    }

    file.close();

    return success;
}

bool Inventory::loadInventory(string filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        cout << "Unable to open inventory file.\n";
        return false;
    }

    string line;
    bool success = true;

    while (getline(file, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);

        string productID, rackID, quantityStr;

        if (!getline(ss, productID, ',') ||
            !getline(ss, rackID, ',') ||
            !getline(ss, quantityStr))
        {
            success = false;
            continue;
        }

        try
        {
            int quantity = stoi(quantityStr);

            ResultCode result = addRackEntry(
                productID, rackID, quantity
            );

            if (result != ResultCode::SUCCESS)
                success = false;
        }
        catch (...)
        {
            success = false;
        }
    }

    file.close();

    return success;
}

bool Inventory::validateInventory()
{
    // Traverse the AVL tree
    ProductNode* stack[1000];
    int top = -1;

    if (root != nullptr)
        stack[++top] = root;

    while (top != -1)
    {
        ProductNode* product = stack[top--];

        // Validate product information
        if (product->productID.empty() ||
            product->name.empty() ||
            product->weight <= 0 ||
            product->reorderLevel < 0)
        {
            return false;
        }

        RackStockNode* rack = product->rackHead;

        while (rack != nullptr)
        {
            if (rack->rackID.empty() ||
                rack->totalQuantity < 0 ||
                rack->reservedQuantity < 0 ||
                rack->reservedQuantity > rack->totalQuantity)
            {
                return false;
            }

            int reservationTotal = 0;

            ReservationNode* reservation = rack->reservationHead;

            while (reservation != nullptr)
            {
                if (reservation->orderID.empty() ||
                    reservation->quantity <= 0)
                {
                    return false;
                }

                reservationTotal += reservation->quantity;

                // Check duplicate order reservations in this rack
                ReservationNode* check = reservation->next;

                while (check != nullptr)
                {
                    if (check->orderID == reservation->orderID)
                        return false;

                    check = check->next;
                }

                reservation = reservation->next;
            }

            if (reservationTotal != rack->reservedQuantity)
                return false;

            // Check duplicate rack IDs for this product
            RackStockNode* checkRack = rack->next;

            while (checkRack != nullptr)
            {
                if (checkRack->rackID == rack->rackID)
                    return false;

                checkRack = checkRack->next;
            }

            rack = rack->next;
        }

        if (product->left != nullptr)
            stack[++top] = product->left;

        if (product->right != nullptr)
            stack[++top] = product->right;
    }

    return true;
}