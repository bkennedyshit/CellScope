# Vector 01 — PINE IPC surface expansion

## Current-State Analysis
PINE is RPCS3's existing IPC mechanism located primarily in `rpcs3/Emu/IPC_socket.cpp`, `rpcs3/Emu/IPC_socket.h`, and `3rdparty/pine/pine_server.h`. Currently, it exposes a narrow set of operations like memory read/write, obtaining version, title, emulator status, ID, and UUID. It operates over TCP on Windows and Unix domain sockets/TCP on Unix-like systems.

## Proposed Hook Points
1. `3rdparty/pine/pine_server.h:337`: Added `MsgV2 = 0x10` to the `IPCCommand` enum inside `pine_server.h` to enable the server parsing loop to intercept the V2 protocol. Handled within `ParseCommand`.
2. `rpcs3/Emu/IPC_socket.h:45`: Added `handle_v2_command` static method definition to `IPC_impl`.
3. `rpcs3/Emu/IPC_socket.cpp:97`: Implemented `handle_v2_command` logic allowing `MsgV2` to act as an envelope for V2 commands like `V2_Negotiate`, `V2_TogglePause`, `V2_SubscribeEvent`, and `V2_PollEvents`.

## Chosen Approach
The chosen approach ensures full backward compatibility with the existing v1 protocol by encapsulating the new protocol inside a single new `IPCCommand` called `MsgV2 (0x10)`. The `pine_server` delegates payload processing for `MsgV2` to `IPC_impl::handle_v2_command`.
- `V2_Negotiate`: Returns the new protocol version and negotiated capabilities.
- `V2_TogglePause`: Toggles the emulation execution state.
- `V2_SubscribeEvent` / `V2_PollEvents`: Simulates event subscriptions (e.g., syscall trace streams) which enables an asynchronous notification simulation over a synchronous polling mechanism.

## Alternatives Considered
- **Replacing existing commands**: Modifying the existing commands directly was considered, but the goal explicitly requires backward compatibility with v1. Wrapping V2 inside a new Msg opcode preserves the exact V1 formats.
- **Bi-directional event streams via new socket**: PINE is fundamentally request/response over one socket. Introducing asynchronous server-pushes might break clients relying on strict sequence replies. Thus, `V2_PollEvents` was added so clients poll when they expect stream data.

## Risk
- **Stability**: Minimal risk to the emulator stability since the implementation resides strictly within the IPC loop handler on its own thread, shielded behind the `RPCS3_FORK_PROBE_01` compile flag.
- **Performance**: No overhead is added to the actual emulation loop. The `handle_v2_command` is lightweight and only executes when IPC commands are received.

## Benchmark Plan
- **Setup**: Emulation in a standard state (e.g., using headless or basic execution).
- **Measurement**: Send 10,000 `V2_PollEvents` via `pinectl` and measure response throughput to ensure the string conversions and dummy syscall JSON formatting do not exceed ~50ms total latency overhead for event polling.
