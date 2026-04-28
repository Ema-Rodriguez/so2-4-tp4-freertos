#ifndef ALARM_TASK_H
#define ALARM_TASK_H

#include "utils.h"

extern volatile int requestedAlarmThreshold;

void vStartAlarmTask(void);

#endif
