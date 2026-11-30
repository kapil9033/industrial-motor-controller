# Phase 24A–D — Host prototype evidence and backlog

24A: standalone host verification/evidence bundle script (Python standard library, existing CMake targets). 24B: trace schema v2 appends six fields to existing CSV columns: schema_version=2, zero-based delivery event_index, dropped_total (total dropped at export), pre_status, post_status and inhibit. Optional fields remain blank; numeric enum values use current declaration order. No change to control decisions, no new production transport. Consumers must read header/version, not assume exact old width. Dropped logs remain incomplete; evidence script rejects them. 24C: fresh host build, CTest, Python motion tests, run each scenario twice and compare bytes, validate expected trace outcomes and record SHA256/source commit in manifest. This is repeatability within one build, not cross-toolchain bit reproducibility. No packaging of production firmware. 24D: backlog priority below.

Run: python3 scripts/verify_host_prototype.py from clean tracked tree. Expected 15 CTest entries, five Python tests, four validated repeatable traces, HOST_EVIDENCE_PASS. Use default single-config generator (macOS Unix Makefiles baseline). Script creates unique build directory. No hardware needed.

Prioritized next work:
1. G1 independent hardware inhibit architecture and qualified review; exact board revision/route evidence, reset/fault/power sequencing, instrument access; Phase 18 HOLD.
2. Host boundary gaps: explicit stop cause, full stop identity mapping, diagnostic stable enum protocol and overflow evidence; scheduler has no autonomous watchdog; no authenticated command transport.
3. Phase 25A–D: versioned host-only command/telemetry wire contract, strict decoder, loopback transport and negative tests; no actual EtherCAT stack or target linkage.
4. Production target runtime/ADC/current control, motor alignment, mechanical load/brake assessment, actual device adapters and HIL only after prerequisites.
5. Formal requirements, FMEA/HARA and qualification plan; no certification claim.

No production threshold or hardware configuration chosen. G1 HOLD.
