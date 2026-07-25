/* ULP pulse counter with time based wake conditions.
   Derived from the ESP-IDF ULP pulse counting example (CC0 / Public Domain).

   The program runs every wakeup period (1 ms). It debounces the input,
   counts signal edges, and wakes the SoC when any of these hold:
     - flow starts (first edge after an idle period)
     - flow is ongoing and active_ticks reaches flow_period_ticks
     - flow has been idle for flow_stop_ticks (final report, once)
     - edge_count reaches edge_count_to_wake_up (volume / overflow guard)
   Ticks are counted in units of the wakeup period. flow_active tracks the
   physical flow state and is owned by the ULP; the CPU never clears it, so
   flow start is detected once per usage rather than once per report.
 */

#include "soc/rtc_cntl_reg.h"
#include "soc/rtc_io_reg.h"
#include "soc/soc_ulp.h"

	.bss

	.global next_edge
next_edge:
	.long 0

	.global debounce_counter
debounce_counter:
	.long 0

	.global debounce_max_count
debounce_max_count:
	.long 0

	.global edge_count
edge_count:
	.long 0

	.global edge_count_to_wake_up
edge_count_to_wake_up:
	.long 0

	.global io_number
io_number:
	.long 0

	/* Ticks since the last edge, while flowing. */
	.global idle_ticks
idle_ticks:
	.long 0

	/* Free running ticks since the last report, anchored at flow start. */
	.global active_ticks
active_ticks:
	.long 0

	/* 1 while flow is ongoing. Set on flow start, cleared on flow stop. */
	.global flow_active
flow_active:
	.long 0

	/* Wake this many idle ticks after flow stops. 0 disables. */
	.global flow_stop_ticks
flow_stop_ticks:
	.long 0

	/* Wake every this many ticks while flowing. 0 disables. */
	.global flow_period_ticks
flow_period_ticks:
	.long 0

	.text
	.global entry
entry:
	/* Free running tick counter, reset on flow start and by the CPU. */
	move r3, active_ticks
	ld r2, r3, 0
	add r2, r2, 1
	st r2, r3, 0

	/* Load io_number */
	move r3, io_number
	ld r3, r3, 0

	move r0, r3
	jumpr read_io_high, 16, ge

	/* Read the value of lower 16 RTC IOs into R0 */
	READ_RTC_REG(RTC_GPIO_IN_REG, RTC_GPIO_IN_NEXT_S, 16)
	rsh r0, r0, r3
	jump read_done

read_io_high:
	READ_RTC_REG(RTC_GPIO_IN_REG, RTC_GPIO_IN_NEXT_S + 16, 2)
	sub r3, r3, 16
	rsh r0, r0, r3

read_done:
	and r0, r0, 1
	move r3, next_edge
	ld r3, r3, 0
	add r3, r0, r3
	and r3, r3, 1
	jump changed, eq

	/* Not changed: reset debounce_counter, count an idle tick. */
	move r3, debounce_max_count
	move r2, debounce_counter
	ld r3, r3, 0
	st r3, r2, 0
	move r3, idle_ticks
	ld r2, r3, 0
	add r2, r2, 1
	st r2, r3, 0
	jump evaluate

	.global changed
changed:
	/* Has debounce_counter reached zero? */
	move r3, debounce_counter
	ld r2, r3, 0
	add r2, r2, 0
	jump edge_detected, eq
	sub r2, r2, 1
	st r2, r3, 0
	halt

	.global edge_detected
edge_detected:
	/* Reset debounce_counter to debounce_max_count */
	move r3, debounce_max_count
	move r2, debounce_counter
	ld r3, r3, 0
	st r3, r2, 0

	/* Flip next_edge */
	move r3, next_edge
	ld r2, r3, 0
	add r2, r2, 1
	and r2, r2, 1
	st r2, r3, 0

	/* Increment edge_count */
	move r3, edge_count
	ld r2, r3, 0
	add r2, r2, 1
	st r2, r3, 0

	/* idle_ticks = 0 */
	move r3, idle_ticks
	move r2, 0
	st r2, r3, 0

	/* Was flow inactive? Then this edge starts a new flow. */
	move r3, flow_active
	ld r0, r3, 0
	jumpr flow_ongoing, 1, ge

	/* Flow start: mark active, anchor the period timer, wake now. */
	move r3, flow_active
	move r2, 1
	st r2, r3, 0
	move r3, active_ticks
	move r2, 0
	st r2, r3, 0
	jump wake_up

flow_ongoing:
	/* Wake if edge_count reached the volume / overflow threshold. */
	move r3, edge_count
	ld r2, r3, 0
	move r3, edge_count_to_wake_up
	ld r3, r3, 0
	sub r3, r3, r2
	jump wake_up, eq
	jump evaluate

	/* Common per tick evaluation of the time based wake conditions. */
evaluate:
	move r3, flow_active
	ld r0, r3, 0
	jumpr idle_halt, 1, lt

	/* Flow stopped? Wake when idle_ticks reaches flow_stop_ticks. */
	move r3, flow_stop_ticks
	ld r0, r3, 0
	jumpr check_period, 1, lt
	move r3, idle_ticks
	ld r0, r3, 0
	move r3, flow_stop_ticks
	ld r3, r3, 0
	sub r3, r0, r3
	jump flow_stopped, eq

check_period:
	/* Periodic report while flowing, when enabled. */
	move r3, flow_period_ticks
	ld r0, r3, 0
	jumpr idle_halt, 1, lt
	move r3, active_ticks
	ld r0, r3, 0
	move r3, flow_period_ticks
	ld r3, r3, 0
	sub r3, r0, r3
	jump wake_up, eq

idle_halt:
	halt

flow_stopped:
	/* Clear flow_active so this fires once and the next edge starts fresh. */
	move r3, flow_active
	move r2, 0
	st r2, r3, 0
	jump wake_up
