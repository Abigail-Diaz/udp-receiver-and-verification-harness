# C++ UDP Receiver & Verification Harness

## Description
A C++20 UDP receiver that parses a custom minimal binary packet format (without external protocol libraries like MAVLink), rejects malformed or corrupted packets safely, tracks packet-health counters, feeds a dashboard, and shuts down cleanly on SIGINT/SIGTERM. It is paired with a two-layer test suite—GoogleTest for unit tests and pytest for live localhost subprocess fault injection—along with AddressSanitizer/UndefinedBehaviorSanitizer verification and automated GitHub Actions CI.
