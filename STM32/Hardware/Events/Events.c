#include "Events.h"
static Event_Queue event_queue = {0};
Event_Queue* get_Event() { return &event_queue; };

uint8_t Event_Pop(Event_t** ev) {
    if (event_queue.tail == event_queue.head) {
        return 0;
    }
    *ev = &event_queue.events[event_queue.head];

    event_queue.head = (event_queue.head + 1) & EVENTS_QUEUE_SIZE;
    return 1;
}
uint8_t Event_Empty(void) { return event_queue.tail == event_queue.head; }
uint8_t Event_Push(uint16_t id, void* data) {
    __disable_irq();
    uint8_t next_tail = (event_queue.tail + 1) & EVENTS_QUEUE_SIZE;
    if (next_tail == event_queue.head) {
        // 预留报警
    }
    event_queue.events[event_queue.tail].data = data;
    event_queue.events[event_queue.tail].id = id;
    event_queue.tail = next_tail;
    __enable_irq();
    return 1;
}
