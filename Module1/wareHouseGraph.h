#ifndef WAREHOUSEGRAPH_H
#define WAREHOUSEGRAPH_H

#include <iostream>
#include <string>
#include "../Common.h"
using namespace std;

// one connection in a location's adjacency list
struct EdgeNode {
    string toID;
    int distance;
    PathwayStatus status;
    EdgeNode* next;
};

// one graph node, with extra fields used by BFS and Dijkstra
struct Location {
    string locationID;
    LocationType type;
    string name;
    EdgeNode* edges;
    Location* next;

    int dist;
    int hops;
    bool visited;
    Location* prev;
};

// rack RK## installed at a location
struct RackLocation {
    string rackID;
    string locationID;
    RackLocation* next;
};

struct RouteNode {
    string locationID;
    RouteNode* next;
};

// route as a list of locations plus total distance
struct Route {
    RouteNode* head;
    int totalDistance;
    int count;

    Route();
    ~Route();
    void clear();
    void addFront(string id);
    string toString();
};

class WarehouseGraph {
private:
    Location* head;
    Location* tail;
    int locationCount;

    RackLocation* rackHead;
    RackLocation* rackTail;
    int rackCount;

    Location* findLocation(string id);
    EdgeNode* findEdge(Location* loc, string toID);
    void addEdge(Location* loc, string toID, int distance, PathwayStatus status);
    bool deleteEdge(Location* loc, string toID);
    bool setPathwayStatus(string a, string b, PathwayStatus status);
    bool getTypeFromText(string text, LocationType& t);
    string getTypeName(LocationType t);
    bool toInt(string text, int& value);
    void removeCarriageReturn(string& line);

public:
    WarehouseGraph();
    ~WarehouseGraph();

    bool loadLocations(string fileName);
    bool loadPathways(string fileName);
    bool loadRacks(string fileName);

    bool addLocation(string id, string typeText, string name);
    bool addPathway(string a, string b, int distance);
    bool removePathway(string a, string b);
    bool blockPathway(string a, string b);
    bool reopenPathway(string a, string b);

    bool searchLocation(string id);
    bool locationExists(string id);
    bool isConnected(string from, string to);
    bool findShortestRoute(string from, string to, Route& route);
    void displayRoute(string from, string to);
    void displayGraph();

    string getRackLocation(string rackID);
    int getRackCount();
    string getRackAt(int index);
    bool getNearestPackingStation(string from, string& stationID, Route& route);
};

#endif
