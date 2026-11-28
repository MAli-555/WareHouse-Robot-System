#ifndef COMMON_H
#define COMMON_H

#include <string>
using namespace std;

enum LocationType { RACK, PACKING, CHARGING };

enum PathwayStatus { OPEN, BLOCKED };

// ASSIGNED and CHARGING were repeated, so they have prefixes now
enum OrderStatus {
    PENDING, RESERVED, ORDER_ASSIGNED,
    PARTIALLY_FULFILLED, COMPLETED, CANCELLED
};

enum RobotStatus {
    AVAILABLE, ROBOT_ASSIGNED, WAITING_FOR_CHARGING,
    ROBOT_CHARGING, UNAVAILABLE
};

enum RobotType { PICKER, CARRIER, HEAVY_DUTY };

enum ResultCode {
    SUCCESS, NOT_FOUND, INSUFFICIENT_STOCK,
    INVALID_INPUT, ALREADY_EXISTS, OPERATION_FAILED
};

#endif