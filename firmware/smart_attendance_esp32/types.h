#pragma once
#include <Arduino.h>

struct Student {
  uint16_t fingerId;
  String rollNo;
  String name;
  String department;
};

struct AttendanceMark {
  String date;
  uint16_t fingerId;
  String rollNo;
  String timeStr;
  uint16_t confidence;
};

enum OperatingMode {
  MODE_ATTENDANCE = 0,
  MODE_ENROLL = 1
};

enum EnrollStepState {
  ENROLL_IDLE = 0,
  ENROLL_WAIT_1 = 1,
  ENROLL_WAIT_REMOVE = 2,
  ENROLL_WAIT_2 = 3,
  ENROLL_SUCCESS = 4,
  ENROLL_ERROR = 5
};
