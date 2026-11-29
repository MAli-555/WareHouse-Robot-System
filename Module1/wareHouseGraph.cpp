
#include "wareHouseGraph.h"
#include <fstream>
#include <sstream>
using namespace std;

Route::Route() {
    head = NULL;
    totalDistance = 0;
    count = 0;
}

Route::~Route() {
    clear();
}

void Route::clear() {
    while (head != NULL) {
        RouteNode* temp = head;
        head = head->next;
        delete temp;
    }
    totalDistance = 0;
    count = 0;
}

void Route::addFront(string id) {
    RouteNode* temp = new RouteNode;
    temp->locationID = id;
    temp->next = head;
    head = temp;
    count++;
}

string Route::toString() {
    string result = "";
    RouteNode* temp = head;

    while (temp != NULL) {
        result += temp->locationID;

        if (temp->next != NULL)
            result += " -> ";

        temp = temp->next;
    }

    return result;
}

WarehouseGraph::WarehouseGraph() {
    head = NULL;
    tail = NULL;
    locationCount = 0;
    rackHead = NULL;
    rackTail = NULL;
    rackCount = 0;
}

WarehouseGraph::~WarehouseGraph() {
    while (head != NULL) {
        Location* temp = head;
        head = head->next;

        while (temp->edges != NULL) {
            EdgeNode* edge = temp->edges;
            temp->edges = edge->next;
            delete edge;
        }

        delete temp;
    }

    while (rackHead != NULL) {
        RackLocation* temp = rackHead;
        rackHead = rackHead->next;
        delete temp;
    }
}

Location* WarehouseGraph::findLocation(string id) {
    Location* temp = head;

    while (temp != NULL) {
        if (temp->locationID == id)
            return temp;

        temp = temp->next;
    }

    return NULL;
}

EdgeNode* WarehouseGraph::findEdge(Location* loc, string toID) {
    EdgeNode* temp = loc->edges;

    while (temp != NULL) {
        if (temp->toID == toID)
            return temp;

        temp = temp->next;
    }

    return NULL;
}

void WarehouseGraph::addEdge(Location* loc, string toID, int distance, PathwayStatus status) {
    EdgeNode* temp = new EdgeNode;
    temp->toID = toID;
    temp->distance = distance;
    temp->status = status;
    temp->next = NULL;

    if (loc->edges == NULL) {
        loc->edges = temp;
    }
    else {
        EdgeNode* current = loc->edges;

        while (current->next != NULL)
            current = current->next;

        current->next = temp;
    }
}

bool WarehouseGraph::deleteEdge(Location* loc, string toID) {
    EdgeNode* temp = loc->edges;
    EdgeNode* prev = NULL;

    while (temp != NULL) {
        if (temp->toID == toID) {
            if (prev == NULL)
                loc->edges = temp->next;
            else
                prev->next = temp->next;

            delete temp;
            return true;
        }

        prev = temp;
        temp = temp->next;
    }

    return false;
}

bool WarehouseGraph::getTypeFromText(string text, LocationType& t) {
    string temp = "";

    for (int i = 0; i < (int)text.length(); i++) {
        char ch = text[i];

        if (ch >= 'a' && ch <= 'z')
            ch = ch - 32;

        if (ch >= 'A' && ch <= 'Z')
            temp += ch;
    }

    if (temp == "RACK") {
        t = LocationType::RACK;
        return true;
    }

    if (temp == "PACKING") {
        t = LocationType::PACKING;
        return true;
    }

    if (temp == "CHARGING") {
        t = LocationType::CHARGING;
        return true;
    }

    return false;
}

string WarehouseGraph::getTypeName(LocationType t) {
    if (t == LocationType::RACK)
        return "Rack";

    if (t == LocationType::PACKING)
        return "Packing";

    return "Charging";
}

bool WarehouseGraph::toInt(string text, int& value) {
    stringstream ss(text);
    ss >> value;

    if (ss.fail())
        return false;

    char extra;

    if (ss >> extra)
        return false;

    return true;
}

void WarehouseGraph::removeCarriageReturn(string& line) {
    if (line.length() > 0 && line[line.length() - 1] == '\r')
        line = line.substr(0, line.length() - 1);
}

bool WarehouseGraph::loadLocations(string fileName) {
    ifstream file(fileName.c_str());

    if (!file) {
        cout << "Error: Could not open " << fileName << endl;
        return false;
    }

    string line;
    int lineNo = 0;
    int loaded = 0;

    while (getline(file, line)) {
        lineNo++;
        removeCarriageReturn(line);

        if (line == "")
            continue;

        stringstream ss(line);
        string id, type, name;

        getline(ss, id, '|');
        getline(ss, type, '|');
        getline(ss, name, '|');

        cout << "Line " << lineNo << ": ";

        if (addLocation(id, type, name)) {
            cout << "Location " << id << " loaded." << endl;
            loaded++;
        }
    }

    file.close();
    cout << loaded << " locations loaded." << endl;

    return loaded > 0;
}

bool WarehouseGraph::loadPathways(string fileName) {
    ifstream file(fileName.c_str());

    if (!file) {
        cout << "Error: Could not open " << fileName << endl;
        return false;
    }

    string line;
    int lineNo = 0;
    int loaded = 0;

    while (getline(file, line)) {
        lineNo++;
        removeCarriageReturn(line);

        if (line == "")
            continue;

        stringstream ss(line);
        string a, b, distText, status;

        getline(ss, a, '|');
        getline(ss, b, '|');
        getline(ss, distText, '|');
        getline(ss, status, '|');

        int distance;

        if (!toInt(distText, distance)) {
            cout << "Line " << lineNo << " rejected: distance is not a whole number." << endl;
            continue;
        }

        cout << "Line " << lineNo << ": ";

        if (!addPathway(a, b, distance))
            continue;

        if (status == "BLOCKED" || status == "Blocked" || status == "blocked")
            setPathwayStatus(a, b, PathwayStatus::BLOCKED);

        cout << "Pathway " << a << " - " << b << " loaded." << endl;
        loaded++;
    }

    file.close();
    cout << loaded << " pathways loaded." << endl;

    return loaded > 0;
}

bool WarehouseGraph::loadRacks(string fileName) {
    ifstream file(fileName.c_str());

    if (!file) {
        cout << "Error: Could not open " << fileName << endl;
        return false;
    }

    string line;
    int lineNo = 0;
    int loaded = 0;

    while (getline(file, line)) {
        lineNo++;
        removeCarriageReturn(line);

        if (line == "")
            continue;

        stringstream ss(line);
        string rackID, locID;

        getline(ss, rackID, '|');
        getline(ss, locID, '|');

        Location* loc = findLocation(locID);

        if (rackID.length() < 3 || rackID.substr(0, 2) != "RK") {
            cout << "Line " << lineNo << " rejected: invalid rack ID." << endl;
            continue;
        }

        if (getRackLocation(rackID) != "") {
            cout << "Line " << lineNo << " rejected: rack " << rackID << " already exists." << endl;
            continue;
        }

        if (loc == NULL || loc->type != LocationType::RACK) {
            cout << "Line " << lineNo << " rejected: " << locID << " is not a rack location." << endl;
            continue;
        }

        RackLocation* temp = new RackLocation;
        temp->rackID = rackID;
        temp->locationID = locID;
        temp->next = NULL;

        if (rackHead == NULL)
            rackHead = temp;
        else
            rackTail->next = temp;

        rackTail = temp;
        rackCount++;
        loaded++;
    }

    file.close();
    cout << loaded << " racks loaded." << endl;

    return loaded > 0;
}

bool WarehouseGraph::addLocation(string id, string typeText, string name) {
    if (id.length() < 2 || id[0] != 'L') {
        cout << "Error: Location ID must look like L01." << endl;
        return false;
    }

    if (findLocation(id) != NULL) {
        cout << "Error: Location " << id << " already exists." << endl;
        return false;
    }

    LocationType t;

    if (!getTypeFromText(typeText, t)) {
        cout << "Error: Type must be Rack, Packing or Charging." << endl;
        return false;
    }

    Location* temp = new Location;
    temp->locationID = id;
    temp->type = t;
    temp->name = name;
    temp->edges = NULL;
    temp->next = NULL;
    temp->dist = -1;
    temp->hops = 0;
    temp->visited = false;
    temp->prev = NULL;

    if (head == NULL)
        head = temp;
    else
        tail->next = temp;

    tail = temp;
    locationCount++;

    return true;
}

bool WarehouseGraph::addPathway(string a, string b, int distance) {
    Location* loc1 = findLocation(a);
    Location* loc2 = findLocation(b);

    if (loc1 == NULL || loc2 == NULL) {
        cout << "Error: Both locations must exist." << endl;
        return false;
    }

    if (a == b) {
        cout << "Error: A pathway needs two different locations." << endl;
        return false;
    }

    if (distance <= 0) {
        cout << "Error: Distance must be greater than 0." << endl;
        return false;
    }

    if (findEdge(loc1, b) != NULL) {
        cout << "Error: Pathway " << a << " - " << b << " already exists." << endl;
        return false;
    }

    addEdge(loc1, b, distance, PathwayStatus::OPEN);
    addEdge(loc2, a, distance, PathwayStatus::OPEN);

    return true;
}

bool WarehouseGraph::removePathway(string a, string b) {
    Location* loc1 = findLocation(a);
    Location* loc2 = findLocation(b);

    if (loc1 == NULL || loc2 == NULL || findEdge(loc1, b) == NULL) {
        cout << "Error: Pathway " << a << " - " << b << " not found." << endl;
        return false;
    }

    deleteEdge(loc1, b);
    deleteEdge(loc2, a);

    return true;
}

bool WarehouseGraph::setPathwayStatus(string a, string b, PathwayStatus status) {
    Location* loc1 = findLocation(a);
    Location* loc2 = findLocation(b);

    if (loc1 == NULL || loc2 == NULL)
        return false;

    EdgeNode* edge1 = findEdge(loc1, b);
    EdgeNode* edge2 = findEdge(loc2, a);

    if (edge1 == NULL || edge2 == NULL)
        return false;

    edge1->status = status;
    edge2->status = status;

    return true;
}

bool WarehouseGraph::blockPathway(string a, string b) {
    Location* loc = findLocation(a);

    if (loc == NULL || findEdge(loc, b) == NULL) {
        cout << "Error: Pathway " << a << " - " << b << " not found." << endl;
        return false;
    }

    if (findEdge(loc, b)->status == PathwayStatus::BLOCKED) {
        cout << "Error: Pathway is already blocked." << endl;
        return false;
    }

    return setPathwayStatus(a, b, PathwayStatus::BLOCKED);
}

bool WarehouseGraph::reopenPathway(string a, string b) {
    Location* loc = findLocation(a);

    if (loc == NULL || findEdge(loc, b) == NULL) {
        cout << "Error: Pathway " << a << " - " << b << " not found." << endl;
        return false;
    }

    if (findEdge(loc, b)->status == PathwayStatus::OPEN) {
        cout << "Error: Pathway is not blocked." << endl;
        return false;
    }

    return setPathwayStatus(a, b, PathwayStatus::OPEN);
}

bool WarehouseGraph::searchLocation(string id) {
    Location* loc = findLocation(id);

    if (loc == NULL) {
        cout << "Location " << id << " not found." << endl;
        return false;
    }

    cout << loc->locationID << "  " << getTypeName(loc->type) << "  " << loc->name << endl;
    cout << "Connections: ";

    EdgeNode* temp = loc->edges;

    if (temp == NULL)
        cout << "none";

    while (temp != NULL) {
        cout << temp->toID << "(" << temp->distance;

        if (temp->status == PathwayStatus::BLOCKED)
            cout << ", BLOCKED";

        cout << ")  ";
        temp = temp->next;
    }

    cout << endl;

    return true;
}

bool WarehouseGraph::locationExists(string id) {
    return findLocation(id) != NULL;
}

void WarehouseGraph::displayGraph() {
    if (head == NULL) {
        cout << "No locations." << endl;
        return;
    }

    cout << "\n=========== Warehouse Layout ===========" << endl;

    Location* loc = head;

    while (loc != NULL) {
        cout << loc->locationID << " [" << getTypeName(loc->type) << ", " << loc->name << "] -> ";

        EdgeNode* temp = loc->edges;

        if (temp == NULL)
            cout << "no connections";

        while (temp != NULL) {
            cout << temp->toID << "(" << temp->distance;

            if (temp->status == PathwayStatus::BLOCKED)
                cout << ", BLOCKED";

            cout << ")";

            if (temp->next != NULL)
                cout << ", ";

            temp = temp->next;
        }

        cout << endl;
        loc = loc->next;
    }

    cout << "\nRacks: ";

    RackLocation* temp = rackHead;

    if (temp == NULL)
        cout << "none";

    while (temp != NULL) {
        cout << temp->rackID << " at " << temp->locationID;

        if (temp->next != NULL)
            cout << ", ";

        temp = temp->next;
    }

    cout << "\n========================================" << endl;
}

struct BfsQueueNode {
    Location* loc;
    BfsQueueNode* next;
};

bool WarehouseGraph::isConnected(string from, string to) {
    Location* start = findLocation(from);
    Location* end = findLocation(to);

    if (start == NULL || end == NULL) {
        cout << "Error: Start or end location does not exist." << endl;
        return false;
    }

    Location* temp = head;

    while (temp != NULL) {
        temp->visited = false;
        temp = temp->next;
    }

    BfsQueueNode* front = new BfsQueueNode;
    front->loc = start;
    front->next = NULL;

    BfsQueueNode* rear = front;

    start->visited = true;
    bool found = false;

    while (front != NULL) {
        BfsQueueNode* node = front;
        front = front->next;

        if (front == NULL)
            rear = NULL;

        Location* loc = node->loc;
        delete node;

        if (loc == end) {
            found = true;
            break;
        }

        EdgeNode* edge = loc->edges;

        while (edge != NULL) {
            Location* nextLoc = findLocation(edge->toID);

            if (edge->status == PathwayStatus::OPEN && !nextLoc->visited) {
                nextLoc->visited = true;

                BfsQueueNode* newNode = new BfsQueueNode;
                newNode->loc = nextLoc;
                newNode->next = NULL;

                if (rear == NULL)
                    front = newNode;
                else
                    rear->next = newNode;

                rear = newNode;
            }

            edge = edge->next;
        }
    }

    while (front != NULL) {
        BfsQueueNode* temp = front;
        front = front->next;
        delete temp;
    }

    return found;
}

bool WarehouseGraph::findShortestRoute(string from, string to, Route& route) {
    route.clear();

    Location* start = findLocation(from);
    Location* end = findLocation(to);

    if (start == NULL || end == NULL)
        return false;

    Location* temp = head;

    while (temp != NULL) {
        temp->dist = -1;
        temp->hops = 0;
        temp->visited = false;
        temp->prev = NULL;
        temp = temp->next;
    }

    start->dist = 0;

    while (true) {
        Location* current = NULL;
        temp = head;

        while (temp != NULL) {
            if (!temp->visited && temp->dist >= 0) {
                if (current == NULL || temp->dist < current->dist ||
                    (temp->dist == current->dist && temp->hops < current->hops))
                    current = temp;
            }

            temp = temp->next;
        }

        if (current == NULL || current == end)
            break;

        current->visited = true;
        EdgeNode* edge = current->edges;

        while (edge != NULL) {
            if (edge->status == PathwayStatus::OPEN) {
                Location* nextLoc = findLocation(edge->toID);

                int newDist = current->dist + edge->distance;
                int newHops = current->hops + 1;

                if (!nextLoc->visited) {
                    if (nextLoc->dist == -1 || newDist < nextLoc->dist ||
                        (newDist == nextLoc->dist && newHops < nextLoc->hops)) {
                        nextLoc->dist = newDist;
                        nextLoc->hops = newHops;
                        nextLoc->prev = current;
                    }
                }
            }

            edge = edge->next;
        }
    }

    if (end->dist == -1)
        return false;

    Location* routeNode = end;

    while (routeNode != NULL) {
        route.addFront(routeNode->locationID);
        routeNode = routeNode->prev;
    }

    route.totalDistance = end->dist;

    return true;
}

void WarehouseGraph::displayRoute(string from, string to) {
    if (findLocation(from) == NULL || findLocation(to) == NULL) {
        cout << "Error: Start or end location does not exist." << endl;
        return;
    }

    Route route;

    if (!findShortestRoute(from, to, route)) {
        cout << "No route exists from " << from << " to " << to << "." << endl;
        return;
    }

    cout << "Route: " << route.toString() << endl;
    cout << "Total distance: " << route.totalDistance << endl;
}

string WarehouseGraph::getRackLocation(string rackID) {
    RackLocation* temp = rackHead;

    while (temp != NULL) {
        if (temp->rackID == rackID)
            return temp->locationID;

        temp = temp->next;
    }

    return "";
}

int WarehouseGraph::getRackCount() {
    return rackCount;
}

string WarehouseGraph::getRackAt(int index) {
    if (index < 0 || index >= rackCount)
        return "";

    RackLocation* temp = rackHead;

    for (int i = 0; i < index; i++)
        temp = temp->next;

    return temp->rackID;
}

bool WarehouseGraph::getNearestPackingStation(string from, string& stationID, Route& route) {
    bool found = false;
    int bestDist = 0;

    Location* temp = head;

    while (temp != NULL) {
        if (temp->type == LocationType::PACKING) {
            Route currentRoute;

            if (findShortestRoute(from, temp->locationID, currentRoute)) {
                if (!found || currentRoute.totalDistance < bestDist ||
                    (currentRoute.totalDistance == bestDist && temp->locationID < stationID)) {
                    found = true;
                    bestDist = currentRoute.totalDistance;
                    stationID = temp->locationID;
                }
            }
        }

        temp = temp->next;
    }

    if (found)
        findShortestRoute(from, stationID, route);

    return found;
}
