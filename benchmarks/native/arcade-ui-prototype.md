# Arcade UI reference specification

Reference design using VDP text cells rather than the release game's vector font. Title and top ten alternate every 480 MOS VBLANK ticks. Fire starts a game. Game over waits 120 ticks before initials entry or scores. Up/down cycle 42 characters, left/right select position, fire advances or saves on the third position. Last initials are retained in RAM. SD files: `/agonoids.his`, `/agonoids.tmp`, `/agonoids.bak`. Save failure is shown on the score screen. Escape exits.

A host persistence smoke test is documented as successful; native compilation and SD rename support are unverified for this reference design. This note is a specification, not a standalone executable benchmark.
