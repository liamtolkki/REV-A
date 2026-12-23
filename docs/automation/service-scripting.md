# Service scripting

**Proposed**

Let players subscribe to equipment events, schedule checks and persist state. A service could forecast time until the slag yard fills and request a haul only when no active order exists.

Proposed test — deliver the same alert twice, restart the service and delay the truck. Verify one active order and a visible escalation if storage still runs out. Expose scoped game APIs with bounded execution and logs. Syntax remains open.
