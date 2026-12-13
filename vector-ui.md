# Vector user interface

All game screens use the custom stroke font and resident VDP glyph buffers. The HUD uses 12-pixel text. Rendering uses a 4096-byte command buffer, including the highscore table. Optional raster diagnostics (`--diag`) and CLI text are separate from the vector UI. Standard VDP firmware is sufficient.

See [HANDOVER.md](HANDOVER.md) for glyph coverage, buffer allocation and rendering conventions, and [UI layout](ui-layout.md) for placement rules.
