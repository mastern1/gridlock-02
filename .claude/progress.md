# Progress

**Branch:** `claude/relaxed-pascal-dbarek` (phase 1)
**Phase:** 0 done, 1 starting.

- Done: survey of all macOS code (about 300 lines use it: text and painting around 3500-3750, scattered
  CGContext calls in the sign painters, audio output 43359-43400, ink baking 69127-69258, save folder 72444,
  window 74089-74537). Memory files written.
- In progress: building SDL3 on this machine; four readers checking the rest for Linux hazards.
- **Next step:** choose the fonts, then write the Cairo/FreeType painting layer in section 3.
