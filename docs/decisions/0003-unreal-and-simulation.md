# 0003 — Unreal Engine and standalone simulation

**Accepted**

## Context

The first playable checkpoint needs a 3D character and interactions. Inventory and timed work also need repeatable tests without an editor or graphics device.

## Choice

Use Unreal Engine 5.9 with C++ for the client. Target Win64 first. Keep the simulation buildable as standalone C++ with no Unreal headers or runtime. The client supplies commands and elapsed time and presents the resulting state.

## Consequences

Build the [client](../technical/build.md) with Unreal Build Tool. Store Unreal binary packages in Git LFS. Test simulation rules separately and check integration when a client adapter exists. Avoid duplicating authoritative inventory or work progress in actors.

## Reconsideration

Review the boundary if measured integration costs threaten the prototype or the standalone tests cannot reproduce gameplay outcomes. Revisit the toolchain before changing engine versions or adding target platforms.
