# Local controllers

**Proposed**

A proposed controller reads local inputs, executes a bounded update and writes outputs. Example logic — stop on overtemperature or invalid sensor, otherwise start below the low threshold and stop above the high threshold.

Test restart with the tank halfway full, a disconnected sensor and a failed uplink. Specify safe startup per machine. Language and resource limits remain open.
