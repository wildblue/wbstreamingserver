# Object-oriented design principles

**Status:** Active engineering guidance  
**Scope:** C++ runtime, interfaces, tests and integration work in this repository.

This project applies the practical analysis, design and programming principles taught by *Object-Oriented Analysis and Design from Head First*. The goal is not to maximize classes or abstraction. The goal is to keep responsibilities explicit, dependencies narrow, changes local and features independently testable.

## 1. Start with responsibilities and contracts

Before implementation, describe:
- the behavior the system needs;
- the object or component responsible for it;
- the data it owns and the lifetime of that data;
- the contract it provides to callers;
- the failure, cancellation, backpressure and shutdown behavior;
- observable acceptance tests.

Model the domain and data flow before choosing class names. A class should have one coherent reason to change. Keep orchestration separate from policy, device access, storage and presentation.

## 2. Prefer composition and dependency inversion

- Compose small collaborators instead of building deep inheritance trees.
- Depend on narrow interfaces at boundaries; keep concrete libraries and hardware SDKs behind adapters.
- Inject collaborators at construction or an explicit initialization boundary.
- Keep interface contracts owned by the subsystem that defines their semantics.
- Do not introduce a general-purpose framework when one small interface or value type is enough.

Typical seams include `IVideoSource`, `IVideoEncoder`, `IStreamTransport`, frame consumers and optional processing backends. Introduce or expand a seam only when a real second implementation, independent test, lifecycle boundary or platform variation justifies it.

## 3. Use patterns to solve a demonstrated problem

Patterns are tools, not goals. Prefer:
- **Strategy** for interchangeable encoding, transport or processing policy.
- **Adapter** to isolate V4L2, FFmpeg, vendor media/NPU SDKs and external services.
- **Observer / publish-subscribe** for independent frame consumers, with explicit queue and ownership rules.
- **Factory** where platform/capability selection is genuinely variable.
- **State** for lifecycle protocols whose legal transitions need enforcement.
- **Value objects** for immutable frame metadata, timestamps, codec parameters and configuration.
- **Dependency injection** to test orchestration without physical devices.

Avoid service locators, global mutable state, speculative plugin systems and abstraction layers that merely forward every call.

## 4. Protect ownership, timing and the live path

- Make ownership and lifetime explicit in every interface.
- Prefer immutable snapshots or clearly transferred ownership across asynchronous boundaries.
- Bound every queue and define overflow policy, drop accounting and shutdown behavior.
- Keep slow disk I/O, network waits, inference and optional consumers off the capture/encode critical path.
- Treat timestamps, clock domains, sequence numbers and units as contract fields, not incidental metadata.
- Measure copies, queueing and latency before claiming zero-copy or real-time performance.

## 5. Design for test substitution

Every hardware or external-system boundary should have a deterministic test substitute where practical. Unit tests exercise local rules; component tests exercise collaborating objects; integration tests prove real encode/transport/decode paths; hardware qualification proves behavior on named devices.

A fake backend proves orchestration behavior only. It does not prove a physical camera, board SDK, RF link or hardware codec works.

## 6. Keep changes local

A feature should be implementable by changing its owning component and its tests, not by editing many unrelated consumers. If one feature requires edits across many modules, pause and identify the missing contract or misplaced responsibility before expanding the patch.

## Review questions

- Does each class have one clear responsibility?
- Are dependencies pointing toward stable abstractions rather than platform details?
- Is object lifetime and ownership explicit?
- Can the component be tested without its hardware or slow dependencies?
- Are queues bounded and failures visible?
- Does the change preserve the live video path when optional work fails?
- Is this abstraction required now, or speculative?
