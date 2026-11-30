#include "chargingManager.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>

using namespace std;

ChargingStation::ChargingStation(const string& sid, const string& loc, int n)
	: id(sid), locId(loc), totalSlots(n), used(0),
	  slots(new Robot*[n]), waitingHead(0), waitingTail(0), waitingCount(0), next(0) {
	for (int i = 0; i < n; i++) slots[i] = 0;
}

ChargingStation::~ChargingStation() {
	delete[] slots;
	WaitingNode* node = waitingHead;
	while (node) {
		WaitingNode* nextNode = node->next;
		delete node;
		node = nextNode;
	}
}

int ChargingStation::freeSlots() const { return totalSlots - used; }
int ChargingStation::findFreeSlot() const {
	for (int i = 0; i < totalSlots; i++)
		if (!slots[i]) return i;
	return -1;
}
int ChargingStation::slotOf(const Robot* r) const {
	for (int i = 0; i < totalSlots; i++)
		if (slots[i] == r) return i;
	return -1;
}

ChargingStation* ChargingManager::stationWhereQueued(Robot* r) const {
	for (ChargingStation* station = head; station; station = station->next)
		for (WaitingNode* node = station->waitingHead; node; node = node->next)
			if (node->robot == r) return station;
	return 0;
}

ChargingStation* ChargingManager::stationWhereCharging(Robot* r) const {
	for (ChargingStation* station = head; station; station = station->next)
		if (station->slotOf(r) >= 0) return station;
	return 0;
}

void ChargingManager::occupySlot(ChargingStation* station, Robot* robot) {
	int slot = station->findFreeSlot();
	if (slot < 0) return;
	station->slots[slot] = robot;
	station->used++;
	robot->setStatus(ROBOT_CHARGING);
	robot->setLocationID(station->locId);
}

string ChargingManager::checkEligible(Robot* robot) const {
	if (!robot) return "robot does not exist";
	if (robot->getStatus() == ROBOT_CHARGING) return "is already charging";
	if (robot->getStatus() != AVAILABLE && robot->getStatus() != WAITING_FOR_CHARGING)
		return "only Available or Waiting for Charging robots can be charged";
	if (stationWhereQueued(robot)) return "is already waiting in a charging queue";
	if (robot->getStatus() == AVAILABLE && robot->getBattery() >= LOW_BATTERY_LIMIT)
		return "does not need charging";
	return "";
}

string ChargingManager::checkReach(Robot* robot, ChargingStation* station, int& dist) {
	Route route;
	if (!graph.findShortestRoute(robot->getLocationID(), station->locId, route))
		return "no route from " + robot->getLocationID() + " to " + station->locId;
	dist = route.totalDistance;
	if (dist * robot->getRate() > robot->getBattery())
		return "battery too low to reach " + station->id;
	return "";
}

void ChargingManager::startNextFromQueue(ChargingStation* station) {
	if (!station) return;
	while (station->freeSlots() > 0 && station->waitingHead) {
		WaitingNode* node = station->waitingHead;
		station->waitingHead = node->next;
		if (!station->waitingHead) station->waitingTail = 0;
		station->waitingCount--;
		Robot* robot = node->robot;
		delete node;
		occupySlot(station, robot);
		cout << "  Next in queue: " << robot->getRobotID()
		     << " starts charging at " << station->id << "\n";
	}
}

ChargingManager::ChargingManager(WarehouseGraph& g, RobotFleet& rl)
	: graph(g), robots(rl), head(0), tail(0), count(0) {}

ChargingManager::~ChargingManager() {
	while (head) {
		ChargingStation* temp = head;
		head = head->next;
		delete temp;
	}
}

ChargingStation* ChargingManager::findStation(const string& id) const {
	for (ChargingStation* station = head; station; station = station->next)
		if (station->id == id) return station;
	return 0;
}

int ChargingManager::loadStations(const string& filename) {
	ifstream input(filename.c_str());
	if (!input) return -1;

	string line;
	int loaded = 0;
	while (getline(input, line)) {
		if (line.empty() || line[0] == '#') continue;
		istringstream stream(line);
		string stationId, locationId;
		int slots = 0;
		if (!(stream >> stationId >> locationId >> slots)) continue;
		if (slots < 1 || slots > 50) continue;
		if (findStation(stationId)) continue;
		if (!graph.locationExists(locationId)) continue;

		bool duplicateLocation = false;
		for (ChargingStation* station = head; station; station = station->next)
			if (station->locId == locationId) duplicateLocation = true;
		if (duplicateLocation) continue;

		ChargingStation* station = new ChargingStation(stationId, locationId, slots);
		if (tail) tail->next = station;
		else head = station;
		tail = station;
		count++;
		loaded++;
	}
	return loaded;
}

void ChargingManager::displayStations() const {
	cout << "\n=== CHARGING STATIONS (" << count << ") ===\n";
	for (ChargingStation* station = head; station; station = station->next) {
		cout << station->id << " @ " << station->locId
		     << " slots: " << station->totalSlots
		     << " free: " << station->freeSlots() << "\n";
		for (int i = 0; i < station->totalSlots; i++) {
			cout << "  slot " << (i + 1) << ": ";
			if (station->slots[i])
				cout << station->slots[i]->getRobotID() << "\n";
			else
				cout << "empty\n";
		}
		cout << "  queue: ";
		for (WaitingNode* node = station->waitingHead; node; node = node->next)
			cout << node->robot->getRobotID() << " -> ";
		cout << "NULL (" << station->waitingCount << " waiting)\n";
	}
}

int ChargingManager::listRobotsNeedingCharge() {
	int found = 0;
	cout << "\nRobots needing charge (below " << LOW_BATTERY_LIMIT << "%):\n";
	for (int i = 0; i < robots.getRobotCount(); i++) {
		Robot* robot = robots.getRobotAt(i);
		if (!robot || robot->getBattery() >= LOW_BATTERY_LIMIT) continue;
		found++;
		cout << "  " << robot->getRobotID() << "  "
		     << robot->getTypeName() << "  battery "
		     << fixed << setprecision(1) << robot->getBattery()
		     << "%  at " << robot->getLocationID()
		     << "  status: " << robot->getStatusName() << "\n";
	}
	if (found == 0) cout << "  none\n";
	return found;
}

string ChargingManager::findStationFor(Robot* robot, ChargingStation*& best,
                                       bool& hasFree, int& dist) {
	best = 0;
	hasFree = false;
	dist = -1;
	if (!robot) return "robot does not exist";
	ChargingStation* bestFree = 0;
	ChargingStation* bestAny = 0;
	int freeDistance = 0, anyDistance = 0;
	bool reachable = false;

	for (ChargingStation* station = head; station; station = station->next) {
		Route route;
		if (!graph.findShortestRoute(robot->getLocationID(), station->locId, route))
			continue;
		reachable = true;
		int distance = route.totalDistance;
		if (distance * robot->getRate() > robot->getBattery()) continue;

		if (!bestAny || distance < anyDistance ||
		    (distance == anyDistance && station->id < bestAny->id)) {
			bestAny = station;
			anyDistance = distance;
		}
		if (station->freeSlots() > 0 && !station->waitingHead &&
		    (!bestFree || distance < freeDistance ||
		     (distance == freeDistance && station->id < bestFree->id))) {
			bestFree = station;
			freeDistance = distance;
		}
	}

	if (bestFree) {
		best = bestFree;
		hasFree = true;
		dist = freeDistance;
		return "";
	}
	if (bestAny) {
		best = bestAny;
		dist = anyDistance;
		return "";
	}
	if (!reachable) return "no charging station is reachable";
	return "battery too low to reach any charging station";
}

bool ChargingManager::isSlotAvailable(const string& stationId) const {
	ChargingStation* station = findStation(stationId);
	return station && station->freeSlots() > 0;
}

bool ChargingManager::enqueueRobot(Robot* robot, ChargingStation* station) {
	if (!station) return false;
	string error = checkEligible(robot);
	if (error.empty()) {
		int distance = 0;
		error = checkReach(robot, station, distance);
	}
	if (!error.empty()) {
		cout << "  " << (robot ? robot->getRobotID() : "robot") << ": " << error << "\n";
		return false;
	}
	WaitingNode* node = new WaitingNode();
	node->robot = robot;
	node->next = 0;
	if (station->waitingTail) station->waitingTail->next = node;
	else station->waitingHead = node;
	station->waitingTail = node;
	station->waitingCount++;
	robot->setStatus(WAITING_FOR_CHARGING);
	cout << "  " << robot->getRobotID() << " joined the queue of "
	     << station->id << "\n";
	startNextFromQueue(station);
	return true;
}

bool ChargingManager::startCharging(Robot* robot, ChargingStation* station) {
	if (!station) return false;
	string error = checkEligible(robot);
	if (error.empty()) {
		int distance = 0;
		error = checkReach(robot, station, distance);
	}
	if (error.empty() && station->waitingHead)
		error = "station " + station->id + " has robots waiting in its queue";
	if (error.empty() && station->freeSlots() == 0)
		error = "station " + station->id + " has no free slot";
	if (!error.empty()) {
		cout << "  " << (robot ? robot->getRobotID() : "robot") << ": " << error << "\n";
		return false;
	}
	occupySlot(station, robot);
	return true;
}

bool ChargingManager::sendToCharge(Robot* robot) {
	if (!robot) return false;
	string error = checkEligible(robot);
	if (!error.empty()) {
		cout << "  " << robot->getRobotID() << ": " << error << "\n";
		return false;
	}
	ChargingStation* station = 0;
	bool hasFree = false;
	int distance = 0;
	error = findStationFor(robot, station, hasFree, distance);
	if (!error.empty()) {
		cout << "  " << robot->getRobotID() << ": " << error << "\n";
		return false;
	}
	if (hasFree) {
		occupySlot(station, robot);
		cout << "  " << robot->getRobotID() << " -> " << station->id
		     << " charging started\n";
	} else {
		return enqueueRobot(robot, station);
	}
	return true;
}

bool ChargingManager::completeCharging(const string& stationId, const string& robotId) {
	ChargingStation* station = findStation(stationId);
	if (!station) return false;
	Robot* robot = robots.searchRobot(robotId);
	if (!robot) return false;
	int slot = station->slotOf(robot);
	if (slot < 0) return false;
	station->slots[slot] = 0;
	station->used--;
	robot->setBattery(100.0);
	robot->setStatus(AVAILABLE);
	startNextFromQueue(station);
	return true;
}

bool ChargingManager::updateBattery(Robot* robot, double value) {
	if (!robot || value < 0 || value > 100) return false;
	robot->setBattery(value);
	if (robot->getStatus() == AVAILABLE && value < LOW_BATTERY_LIMIT)
		robot->setStatus(WAITING_FOR_CHARGING);
	return true;
}

bool ChargingManager::removeFromQueue(const string& robotId) {
	Robot* robot = robots.searchRobot(robotId);
	if (!robot) return false;
	if (stationWhereCharging(robot)) return false;
	ChargingStation* station = stationWhereQueued(robot);
	if (!station) return false;

	WaitingNode* previous = 0;
	for (WaitingNode* node = station->waitingHead; node; node = node->next) {
		if (node->robot == robot) {
			if (previous) previous->next = node->next;
			else station->waitingHead = node->next;
			if (station->waitingTail == node) station->waitingTail = previous;
			station->waitingCount--;
			delete node;
			robot->setStatus(AVAILABLE);
			return true;
		}
		previous = node;
	}
	return false;
}
