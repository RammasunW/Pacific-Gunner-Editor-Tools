# Entity identifiers: standalone lifecycle prototype

This standalone library tests identity bookkeeping. The separate `native/`
folder integrates a copy into an experimental executable; see
`../entity-id-test/README.md` for its scope and test. IDs are case-sensitive and
unique within a level. A declaration belongs to a spawn event ordinal; binding
associates that event with one object. States distinguish not-yet-spawned,
alive, explicitly destroyed, and removed without a recorded destruction.
Destroyed state persists after the object is removed; the same memory address
can then be reused safely for a different ID. Reset clears the table. Unknown
IDs and failed operations do not silently count as destroyed.

`entity_ids_destroy` must only be called after a verified game destruction
event; removal alone deliberately does not imply destruction. The native test
uses a provisional state/health observation; error reporting, restart/save
behavior and repeated spawn/loop semantics remain unverified. The 256-ID limit
is a prototype choice, not an established game limit.
