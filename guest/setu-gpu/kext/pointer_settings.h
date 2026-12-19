/*
 * macOS's pointer settings as one store of the gate's POINTER register
 * (setu_contracts::gate::window). The includer has included setu/gate.h.
 */
#pragma once

/* A number of the I/O Registry, or that it holds none. */
struct setu_setting {
	int known;
	int value;
};

/* A 16.16 tracking speed; macOS's slider ends at 3. */
static inline unsigned long long
setu_pointer_speed(struct setu_setting speed)
{
	if (!speed.known || speed.value < 0 || (unsigned long long)speed.value >= SETU_GATE_POINTER_SPEED_NONE) {
		return SETU_GATE_POINTER_SPEED_NONE;
	}
	return (unsigned long long)speed.value;
}

static inline unsigned long long
setu_pointer_settings(struct setu_setting trackpad, struct setu_setting mouse, struct setu_setting corner,
    struct setu_setting clicking)
{
	unsigned long long value = setu_pointer_speed(trackpad) |
	    setu_pointer_speed(mouse) << SETU_GATE_POINTER_MOUSE_SHIFT;
	if (corner.known && (corner.value == 1 || corner.value == 2)) {
		value |= (unsigned long long)corner.value << SETU_GATE_POINTER_CORNER_SHIFT;
	}
	if (clicking.known) {
		value |= (clicking.value ? 2ULL : 1ULL) << SETU_GATE_POINTER_CLICKING_SHIFT;
	}
	return value;
}
