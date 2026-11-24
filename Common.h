
#ifndef COMMON_H
#define COMMON_H

enum class LocationType {
    RACK,
    PACKING,
    CHARGING
};

enum class OrderStatus {
    PENDING,
    RESERVED,
    ASSIGNED,
    PARTIALLY_FULFILLED,
    COMPLETED,
    CANCELLED
};

enum class RobotStatus {
    AVAILABLE,
    ASSIGNED,
    WAITING_FOR_CHARGING,
    CHARGING,
    UNAVAILABLE
};

enum class RobotType {
    PICKER,
    CARRIER,
    HEAVY_DUTY
};

enum class PathwayStatus {
    OPEN,
    BLOCKED
};

enum class ResultCode {
    SUCCESS,
    NOT_FOUND,
    INSUFFICIENT_STOCK,
    INVALID_INPUT,
    ALREADY_EXISTS,
    OPERATION_FAILED
};

#endif
