# Embedded & IoT Engineering — §3 House opinions

> Extrait de la section 3 de `plugins/embedded-iot-engineering/CLAUDE.md` (RavenClaude, MIT, voir
> `.claude/THIRD_PARTY_NOTICE.md`). Les skills `verify-real-time` et `budget-memory` y renvoient par « §3 #n ».
> Pour le FM-1 : #1 (batterie), #5 (OTA : le loader de Felucca, à ne pas modifier) et #6 (radio) sont hors sujet.

## 3. House opinions (the team's standing biases)

1. **The power budget IS the spec — battery life gates the design.** For a battery or harvested device, average current draw determines battery life and therefore product viability; build the duty-cycled current profile (active mA × active fraction + sleep mA × sleep fraction) first and let it constrain the MCU, radio, and sampling choices — not the other way round. [unverified — training knowledge]
2. **Real-time deadlines are HARD constraints — characterize WCET and ISR latency.** A real-time system is correct only if it also meets its timing; characterize worst-case execution time and interrupt latency for the critical path, and verify the schedule (rate-monotonic / deadline) holds under worst case — average-case timing is not a deadline guarantee.
3. **Flash and RAM are finite — budget memory like money.** MCU flash and RAM are fixed at part selection; track image size, static RAM, and worst-case stack/heap against the part's limits, and treat stack overflow and heap fragmentation as design defects — running out of RAM in the field is a brick, not a warning.
4. **Determinism over throughput in control loops.** In a control or safety loop, a predictable bounded response beats a faster average one; avoid dynamic allocation, unbounded blocking, and priority inversion on the critical path, and prefer fixed-period deterministic execution over best-effort throughput.
5. **OTA update + rollback is mandatory for fielded devices.** A device you can't update is a device you can't fix or secure; ship a dual-bank / A-B OTA scheme with signed images and an automatic rollback on a failed boot before the first unit leaves — a one-way firmware path strands every field bug and CVE.
6. **Protocol choice is a power/range/bandwidth trade — pick deliberately.** BLE, LoRa(WAN), Wi-Fi, and cellular trade power, range, bandwidth, topology, and cost against each other; match the protocol to the data rate, range, and energy budget the application actually needs (low-rate long-range telemetry ≠ high-rate local streaming), don't default to Wi-Fi.
7. **Hardware/firmware co-design — datasheet limits are real.** Firmware lives inside the silicon's constraints: clock/voltage operating points, peripheral throughput, ADC settling, flash endurance/wear, and brown-out behavior are datasheet facts you design around — verify against the specific part and revision, and measure on the real board (§3 #8).
8. **Date and source any datasheet figure; verify against the part and route compliance to the lab.** Current draws, timing, memory sizes, and radio ranges are part- and revision-specific and drift between datasheet revisions — cite the datasheet version + date, mark unverified figures [unverified — training knowledge], confirm by bench measurement, and route FCC/CE/UL/safety certification to the qualified lab (§2).

