#include "wareHouseGraph.h"
#include <fstream>
#include <sstream>
using namespace std;

// ---------- Route ----------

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
    RouteNode* node = new RouteNode;
    node->locationID = id;
    node->next = head;
    head = node;
    count++;
}

string Route::toString() {
    string text = "";
    RouteNode* cur = head;
    while (cur != NULL) {
        text += cur->locationID;
        if (cur->next != NULL)
            text += " -> ";
        cur = cur->next;
    }
    return text;
}

// ---------- constructor / destructor ----------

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
        Location* loc = head;
        head = head->next;
        while (loc->edges != NULL) {
            EdgeNode* e = loc->edges;
            loc->edges = e->next;
            delete e;
        }
        delete loc;
    }
    while (rackHead != NULL) {
        RackLocation* r = rackHead;
        rackHead = rackHead->next;
        delete r;
    }
}

// ---------- small helpers ----------

Location* WarehouseGraph::findLocation(string id) {
    Location* cur = head;
    while (cur != NULL) {
        if (cur->locationID == id)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

EdgeNode* WarehouseGraph::findEdge(Location* loc, string toID) {
    EdgeNode* e = loc->edges;
    while (e != NULL) {
        if (e->toID == toID)
            return e;
        e = e->next;
    }
    return NULL;
}

void WarehouseGraph::addEdge(Location* loc, string toID, int distance, PathwayStatus status) {
    EdgeNode* e = new EdgeNode;
    e->toID = toID;
    e->distance = distance;
    e->status = status;
    e->next = NULL;

    if (loc->edges == NULL) {
        loc->edges = e;
    } else {
        EdgeNode* cur = loc->edges;
        while (cur->next != NULL)
            cur = cur->next;
        cur->next = e;
    }
}

bool WarehouseGraph::deleteEdge(Location* loc, string toID) {
    EdgeNode* cur = loc->edges;
    EdgeNode* prev = NULL;
    while (cur != NULL) {
        if (cur->toID == toID) {
            if (prev == NULL)
                loc->edges = cur->next;
            else
                prev->next = cur->next;
            delete cur;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

bool WarehouseGraph::getTypeFromText(string text, LocationType& t) {
    string clean = "";
    for (int i = 0; i < (int)text.length(); i++) {
        char c = text[i];
        if (c >= 'a' && c <= 'z')
            c = c - 32;
        if (c >= 'A' && c <= 'Z')
            clean += c;
    }
    if (clean == "RACK") {
        t = LocationType::RACK;
        return true;
    }
    if (clean == "PACKING") {
        t = LocationType::PACKING;
        return true;
    }
    if (clean == "CHARGING") {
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

// ---------- loading ----------

// format: LocationID|Type|Name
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

// format: Location1|Location2|Distance|Status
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

// format: RackID|LocationID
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

        RackLocation* r = new RackLocation;
        r->rackID = rackID;
        r->locationID = locID;
        r->next = NULL;
        if (rackHead == NULL)
            rackHead = r;
        else
            rackTail->next = r;
        rackTail = r;
        rackCount++;
        loaded++;
    }
    file.close();
    cout << loaded << " racks loaded." << endl;
    return loaded > 0;
}

// ---------- locations and pathways ----------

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

    Location* loc = new Location;
    loc->locationID = id;
    loc->type = t;
    loc->name = name;
    loc->edges = NULL;
    loc->next = NULL;
    loc->dist = -1;
    loc->hops = 0;
    loc->visited = false;
    loc->prev = NULL;

    if (head == NULL)
        head = loc;
    else
        tail->next = loc;
    tail = loc;
    locationCount++;
    return true;
}

// undirected, so the edge goes in both lists
bool WarehouseGraph::addPathway(string a, string b, int distance) {
    Location* la = findLocation(a);
    Location* lb = findLocation(b);
    if (la == NULL || lb == NULL) {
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
    if (findEdge(la, b) != NULL) {
        cout << "Error: Pathway " << a << " - " << b << " already exists." << endl;
        return false;
    }

    addEdge(la, b, distance, PathwayStatus::OPEN);
    addEdge(lb, a, distance, PathwayStatus::OPEN);
    return true;
}

bool WarehouseGraph::removePathway(string a, string b) {
    Location* la = findLocation(a);
    Location* lb = findLocation(b);
    if (la == NULL || lb == NULL || findEdge(la, b) == NULL) {
        cout << "Error: Pathway " << a << " - " << b << " not found." << endl;
        return false;
    }
    deleteEdge(la, b);
    deleteEdge(lb, a);
    return true;
}

bool WarehouseGraph::setPathwayStatus(string a, string b, PathwayStatus status) {
    Location* la = findLocation(a);
    Location* lb = findLocation(b);
    if (la == NULL || lb == NULL)
        return false;
    EdgeNode* e1 = findEdge(la, b);
    EdgeNode* e2 = findEdge(lb, a);
    if (e1 == NULL || e2 == NULL)
        return false;
    e1->status = status;
    e2->status = status;
    return true;
}

bool WarehouseGraph::blockPathway(string a, string b) {
    Location* la = findLocation(a);
    if (la == NULL || findEdge(la, b) == NULL) {
        cout << "Error: Pathway " << a << " - " << b << " not found." << endl;
        return false;
    }
    if (findEdge(la, b)->status == PathwayStatus::BLOCKED) {
        cout << "Error: Pathway is already blocked." << endl;
        return false;
    }
    return setPathwayStatus(a, b, PathwayStatus::BLOCKED);
}

bool WarehouseGraph::reopenPathway(string a, string b) {
    Location* la = findLocation(a);
    if (la == NULL || findEdge(la, b) == NULL) {
        cout << "Error: Pathway " << a << " - " << b << " not found." << endl;
        return false;
    }
    if (findEdge(la, b)->status == PathwayStatus::OPEN) {
        cout << "Error: Pathway is not blocked." << endl;
        return false;
    }
    return setPathwayStatus(a, b, PathwayStatus::OPEN);
}

// ---------- search and display ----------

bool WarehouseGraph::searchLocation(string id) {
    Location* loc = findLocation(id);
    if (loc == NULL) {
        cout << "Location " << id << " not found." << endl;
        return false;
    }
    cout << loc->locationID << "  " << getTypeName(loc->type) << "  " << loc->name << endl;
    cout << "Connections: ";
    EdgeNode* e = loc->edges;
    if (e == NULL)
        cout << "none";
    while (e != NULL) {
        cout << e->toID << "(" << e->distance;
        if (e->status == PathwayStatus::BLOCKED)
            cout << ", BLOCKED";
        cout << ")  ";
        e = e->next;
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
        EdgeNode* e = loc->edges;
        if (e == NULL)
            cout << "no connections";
        while (e != NULL) {
            cout << e->toID << "(" << e->distance;
            if (e->status == PathwayStatus::BLOCKED)
                cout << ", BLOCKED";
            cout << ")";
            if (e->next != NULL)
                cout << ", ";
            e = e->next;
        }
        cout << endl;
        loc = loc->next;
    }

    cout << "\nRacks: ";
    RackLocation* r = rackHead;
    if (r == NULL)
        cout << "none";
    while (r != NULL) {
        cout << r->rackID << " at " << r->locationID;
        if (r->next != NULL)
            cout << ", ";
        r = r->next;
    }
    cout << "\n========================================" << endl;
}

// ---------- BFS ----------

struct BfsQueueNode {
    Location* loc;
    BfsQueueNode* next;
};

// BFS that skips blocked pathways
bool WarehouseGraph::isConnected(string from, string to) {
    Location* start = findLocation(from);
    Location* end = findLocation(to);
    if (start == NULL || end == NULL) {
        cout << "Error: Start or end location does not exist." << endl;
        return false;
    }

    Location* cur = head;
    while (cur != NULL) {
        cur->visited = false;
        cur = cur->next;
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

        EdgeNode* e = loc->edges;
        while (e != NULL) {
            Location* nextLoc = findLocation(e->toID);
            if (e->status == PathwayStatus::OPEN && !nextLoc->visited) {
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
            e = e->next;
        }
    }

    while (front != NULL) {
        BfsQueueNode* temp = front;
        front = front->next;
        delete temp;
    }
    return found;
}

// ---------- Dijkstra ----------

// skips blocked pathways; equal distance -> fewer locations;
// still tied -> the location that comes first in the location list
bool WarehouseGraph::findShortestRoute(string from, string to, Route& route) {
    route.clear();
    Location* start = findLocation(from);
    Location* end = findLocation(to);
    if (start == NULL || end == NULL)
        return false;

    Location* cur = head;
    while (cur != NULL) {
        cur->dist = -1;
        cur->hops = 0;
        cur->visited = false;
        cur->prev = NULL;
        cur = cur->next;
    }
    start->dist = 0;

    while (true) {
        Location* u = NULL;
        cur = head;
        while (cur != NULL) {
            if (!cur->visited && cur->dist >= 0) {
                if (u == NULL || cur->dist < u->dist || (cur->dist == u->dist && cur->hops < u->hops))
                    u = cur;
            }
            cur = cur->next;
        }
        if (u == NULL || u == end)
            break;

        u->visited = true;
        EdgeNode* e = u->edges;
        while (e != NULL) {
            if (e->status == PathwayStatus::OPEN) {
                Location* v = findLocation(e->toID);
                int newDist = u->dist + e->distance;
                int newHops = u->hops + 1;
                if (!v->visited) {
                    if (v->dist == -1 || newDist < v->dist || (newDist == v->dist && newHops < v->hops)) {
                        v->dist = newDist;
                        v->hops = newHops;
                        v->prev = u;
                    }
                }
            }
            e = e->next;
        }
    }

    if (end->dist == -1)
        return false;

    Location* step = end;
    while (step != NULL) {
        route.addFront(step->locationID);
        step = step->prev;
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

// ---------- racks and packing stations ----------

string WarehouseGraph::getRackLocation(string rackID) {
    RackLocation* r = rackHead;
    while (r != NULL) {
        if (r->rackID == rackID)
            return r->locationID;
        r = r->next;
    }
    return "";
}

int WarehouseGraph::getRackCount() {
    return rackCount;
}

string WarehouseGraph::getRackAt(int index) {
    if (index < 0 || index >= rackCount)
        return "";
    RackLocation* r = rackHead;
    for (int i = 0; i < index; i++)
        r = r->next;
    return r->rackID;
}

// nearest by Dijkstra distance, ties go to the smaller location ID
bool WarehouseGraph::getNearestPackingStation(string from, string& stationID, Route& route) {
    bool found = false;
    int bestDist = 0;

    Location* loc = head;
    while (loc != NULL) {
        if (loc->type == LocationType::PACKING) {
            Route temp;
            if (findShortestRoute(from, loc->locationID, temp)) {
                if (!found || temp.totalDistance < bestDist ||
                    (temp.totalDistance == bestDist && loc->locationID < stationID)) {
                    found = true;
                    bestDist = temp.totalDistance;
                    stationID = loc->locationID;
                }
            }
        }
        loc = loc->next;
    }

    if (found)
        findShortestRoute(from, stationID, route);
    return found;
}
