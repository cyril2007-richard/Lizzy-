#ifndef SENSOR_STATE_H
#define SENSOR_STATE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float rpm;              // 0 - 8000
    float temperature;      // Current temp in Celsius
    float battery_percent;  // 0.0 to 100.0
    bool is_charging;       // True/False
    uint8_t door_mask;      // 4-bit mask: Lf(8), Rf(4), Lr(2), Rr(1)
    char gear;              // 'P', 'R', 'N', 'D'
    char ai_text[256];      // Null-terminated string for AI co-pilot
    uint8_t headlight_state; // 0: OFF, 1: ON, 2: ALERT
    uint8_t turn_signal_state; // 0: OFF, 1: LEFT, 2: RIGHT

    // Thread safety mechanisms (e.g., mutex) should be implemented here
    // For now, adding a simple mutex placeholder for Windows
    void* mutex;
} SensorState;

#endif // SENSOR_STATE_H