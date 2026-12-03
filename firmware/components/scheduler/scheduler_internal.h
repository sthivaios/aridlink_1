#ifndef ARIDLINK_1_FIRMWARE_SCHEDULER_INTERNAL_H
#define ARIDLINK_1_FIRMWARE_SCHEDULER_INTERNAL_H

#define SCHEDULE_VERSION_SIZE 64

// From scheduler_store.c
void scheduler_set_schedule_changed(const bool changed);
bool scheduler_get_schedule_changed();

// From scheduler_parse.c
const Irrigation_Schedule_t *scheduler_get_irrigation_sched_array_pointer(void);
int scheduler_get_parsed_schedule_length(void);

#endif // ARIDLINK_1_FIRMWARE_SCHEDULER_INTERNAL_H
