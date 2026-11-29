
#include <iostream>
#include "wareHouseGraph.h"
using namespace std;

int passed = 0;
int failed = 0;

void check(string testName, bool condition) {
    if (condition) {
        cout << "[PASS] " << testName << endl;
        passed++;
    }
    else {
        cout << "[FAIL] " << testName << endl;
        failed++;
    }
}

int main() {
    WarehouseGraph graph;

    cout << "\n===== LOADING =====\n";
    check("Load locations (bad lines rejected)", graph.loadLocations("test_locations.txt"));
    check("Load pathways (bad lines rejected)", graph.loadPathways("test_pathways.txt"));
    check("Load racks (bad lines rejected)", graph.loadRacks("test_racks.txt"));
    check("RK07 is at L08", graph.getRackLocation("RK07") == "L08");
    check("RK09 rejected (L12 is not a rack location)", graph.getRackLocation("RK09") == "");
    check("3 racks loaded", graph.getRackCount() == 3);
    graph.displayGraph();

    cout << "\n===== SHORTEST ROUTE (PDF example) =====\n";
    Route route;

    check("L01 to L08 found", graph.findShortestRoute("L01", "L08", route));
    check("Route B chosen: L01 -> L02 -> L06 -> L08, distance 11",
          route.toString() == "L01 -> L02 -> L06 -> L08" && route.totalDistance == 11);

    check("Block L02-L06", graph.blockPathway("L02", "L06"));
    graph.findShortestRoute("L01", "L08", route);

    check("Route A after block: L01 -> L03 -> L05 -> L08, distance 14",
          route.toString() == "L01 -> L03 -> L05 -> L08" && route.totalDistance == 14);

    graph.displayRoute("L01", "L08");
    check("Block again fails", !graph.blockPathway("L02", "L06"));
    check("Reopen L02-L06", graph.reopenPathway("L02", "L06"));

    graph.findShortestRoute("L01", "L08", route);
    check("Route B back after reopen", route.totalDistance == 11);

    cout << "\n===== TIE BREAK =====\n";
    graph.findShortestRoute("L01", "L10", route);
    check("Equal distance 6: fewer locations wins (L01 -> L10)",
          route.toString() == "L01 -> L10");

    cout << "\n===== BFS =====\n";
    check("L01 and L08 connected", graph.isConnected("L01", "L08"));
    check("L01 and L11 not connected", !graph.isConnected("L01", "L11"));
    check("L01 and L14 not connected (blocked)", !graph.isConnected("L01", "L14"));
    check("Missing location fails", !graph.isConnected("L01", "L77"));
    check("No route to L11", !graph.findShortestRoute("L01", "L11", route));

    graph.displayRoute("L01", "L11");
    graph.displayRoute("L01", "L77");

    cout << "\n===== ADD / REMOVE =====\n";
    check("Add location L20", graph.addLocation("L20", "Packing", "Packing 3"));
    check("Duplicate location rejected", !graph.addLocation("L20", "Rack", "x"));
    check("Bad ID rejected", !graph.addLocation("X20", "Rack", "x"));
    check("Add pathway L11-L20", graph.addPathway("L11", "L20", 7));
    check("Duplicate pathway rejected", !graph.addPathway("L20", "L11", 3));
    check("Distance 0 rejected", !graph.addPathway("L01", "L20", 0));
    check("L11 reaches L20", graph.isConnected("L11", "L20"));
    check("Remove L11-L20", graph.removePathway("L11", "L20"));
    check("L11 no longer reaches L20", !graph.isConnected("L11", "L20"));
    check("Remove again fails", !graph.removePathway("L11", "L20"));

    cout << "\n===== PACKING STATION =====\n";
    string station;

    check("Nearest packing from L08 is L12",
          graph.getNearestPackingStation("L08", station, route) && station == "L12");

    check("Nearest packing from L03 is L13",
          graph.getNearestPackingStation("L03", station, route) && station == "L13");

    cout << "\n===== SEARCH =====\n";
    check("Search L05", graph.searchLocation("L05"));
    check("Search missing fails", !graph.searchLocation("L77"));

    cout << "\nPassed: " << passed << "   Failed: " << failed << endl;

    return 0;
}
