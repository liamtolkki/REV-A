# Telecommunications

**Proposed**

A remote reading needs a sensor, powered endpoint and working path to the service. Expose timestamps and connectivity. A broken link should produce stale or unavailable data, never a fabricated zero.

Test a local pump controller through a server outage. On reconnect discard expired commands and reconcile actual equipment state before dispatching replacements.
