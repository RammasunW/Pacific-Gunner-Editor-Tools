# Native integration investigation

These addresses apply to the original executable with SHA-256
`970FA957E8D53CF15A2917C083B2E285B42310797B4EDB24B43CEDA61E9988CA`.
They are observations from Ghidra's exported listing, not a working patch.

## Parser and event ownership

- `FUN_00484e00` parses the level event stream. The original token reader skips
  newlines as well as spaces; an optional-argument hook must stop at CR or LF.
- For `event_add_entity`, the current input pointer is stored at `[ebp+8]`
  at `0x4854cb`, and the stack-local event is queued at `0x4854f4`.
  Its address is `[ebp-0x624]`.
- For `event_add_entity_gun`, the input pointer is stored at `[ebp+8]` at
  `0x485711` and the event is queued at `0x485733`. Its address is
  `[ebp-0x6f8]`.
- `FUN_004878f0` appends an event to a vector; `FUN_004879e0` computes an
  index using an element size of `0xd4`. Vector storage can move, so a pointer
  to the stack-local event or vector element is not a safe persistent ID.
- Event field reuse remains unaudited. In particular, assuming that apparently
  unused bytes in a shared event record are safe would risk corrupting another
  event type. Do not change its size or use those bytes without further proof.

## Runtime binding candidates

`FUN_0047eef0` dispatches events and holds the current event at
`[[ebp-0x10]+0x18]` at the sites below. At both sites the game has initialized
a newly allocated friendly object; a hook could attach the options belonging
to that particular event to the new object:

- Ordinary friend: after `0x47f3c6` returns, object pointer is `[ebp-0x18]`.
- Gun-equipped friend: after `0x47f784` returns, object pointer is `[ebp-0x38]`.

These candidate hooks require a verified event-identity scheme and proper
cleanup when objects or levels are destroyed. They have not been tested.
The two spawns may use the same definition and placement but must still be
independently addressable. Enemy creation must be traced separately.

## Existing movement limitations

The user-tested executable checks the shared model name `a_cruiser`, so it
cannot select individual instances. It also replaces an existing `a_lcs` test
and changes a shared steering threshold. A new controller must instead check
per-object metadata and preserve the original landing-craft path. Camera and
minimap hooks must also be gated by the same per-instance metadata. The existing
steering constant is not yet established as a signed degrees-per-second rate.

## Next validation

1. Trace the event vector's creation, iteration, copying and destruction to
   establish an event ordinal or another stable key; reset metadata per level.
2. Trace object deletion and ensure stale entries cannot affect reused pointers.
3. Integrate bounded optional parsing, retaining exact legacy behavior for
   unextended commands and rejecting malformed values safely.
4. Bind event metadata to newly spawned objects in both cases; retain original
   landing craft movement and isolate all camera, minimap and smoothing changes.
5. Build a separate test executable and compare a selected cruiser with an
   identical unselected cruiser, including gun and minimap behavior.

## Event ordinal: promising route

`FUN_0047eef0` starts its dispatch loop at `FUN_00487870()` (vector begin),
compares against `FUN_004878b0()` (vector end), and advances the current event
pointer by `0xd4` bytes. Therefore a side table indexed by
`(current_event - vector_begin) / 0xd4` can distinguish entries even if they
name the same model and placement. During parsing, the matching ordinal can be
calculated from the vector size immediately before appending. This is an
inference from the loop and append routines; verify the vector owner and whether
any code inserts, removes, or reorders entries after parsing. Also verify all
load/reset paths before relying on the key across level transitions. A bounded
table must handle overflow explicitly rather than silently applying settings to
the wrong event.

Further evidence: the event vector's begin and end accessors return fields at
offsets `+4` and `+8` in the vector; the parser appends through the vector at
event-manager offset `+8`, so begin/end are manager fields `+0xc/+0x10`.
`FUN_004875b0` clears all events and is called during the game's clear-all and
quit paths. Resetting the registry at that operation is a candidate; it still
requires checking every path that can replace or reload events.

The entity manager's `FUN_00462540` registers individual entities, and
`FUN_004627b0` deletes all registered entities. `FUN_00462880` deletes
entities of a selected type. Registration is a promising additional safeguard
against allocator address reuse: clear any old binding when *any* entity is
registered, then bind the new ship after registration. The previous proposed
post-initialization hooks occur before registration, so binding there would be
too early if registration performs this clearing. This does not replace the
need to trace individual deletion and other registration/update paths.
