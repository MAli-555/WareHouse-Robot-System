#ifndef CHARGING_H
#define CHARGING_H

#include "../Common.h"
#include "../Module1/wareHouseGraph.h"
#include "../Module4/robot.h"

#define LOW_BATTERY_LIMIT 20.0

struct WaitingNode {
	Robot* robot;
	WaitingNode* next;
};

class ChargingStation {
public:
	string id;
	string locId;
	int totalSlots;
	int used;
	Robot** slots;
	WaitingNode* waitingHead;
	WaitingNode* waitingTail;
	int waitingCount;
	ChargingStation* next;

	ChargingStation(const string& sid, const string& loc, int n);
	~ChargingStation();

	int freeSlots() const;
	int findFreeSlot() const;
	int slotOf(const Robot* r) const;

private:
	ChargingStation(const ChargingStation&);
	ChargingStation& operator=(const ChargingStation&);
};

class ChargingManager {
	WarehouseGraph& graph;
	RobotFleet& robots;
	ChargingStation* head;
	ChargingStation* tail;
	int count;

	ChargingManager(const ChargingManager&);
	ChargingManager& operator=(const ChargingManager&);

	ChargingStation* stationWhereQueued(Robot* r) const;
	ChargingStation* stationWhereCharging(Robot* r) const;
	void occupySlot(ChargingStation* st, Robot* r);
	string checkEligible(Robot* r) const;
	string checkReach(Robot* r, ChargingStation* st, int& dist);
	void startNextFromQueue(ChargingStation* st);

public:
	ChargingManager(WarehouseGraph& g, RobotFleet& rl);
	~ChargingManager();

	ChargingStation* findStation(const string& id) const;
	int loadStations(const string& filename);

	void displayStations() const;
	int listRobotsNeedingCharge();

	string findStationFor(Robot* r, ChargingStation*& best, bool& hasFree, int& dist);
	bool isSlotAvailable(const string& stationId) const;

	bool enqueueRobot(Robot* r, ChargingStation* st);
	bool startCharging(Robot* r, ChargingStation* st);
	bool sendToCharge(Robot* r);
	bool completeCharging(const string& stationId, const string& robotId);
	bool updateBattery(Robot* r, double value);
	bool removeFromQueue(const string& robotId);
};

#endif
