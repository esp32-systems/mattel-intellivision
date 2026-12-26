# Validation

Programs from outside that were tried, and what was seen.

On 25th December 2026, when the shared parts were replaced, 228 cartridges were run for 3,600 frames (a minute) before and after, going past the title and with the controls pressed in a fixed pattern. **The memory, registers, cycles and STIC's picture were the same for all 228.** For six, so were the sound and the speech, sample for sample, and the lists of writes ; for five of those, so was the trace of every instruction.

That shows that nothing was changed, and not that each works. Most weren't looked at.

- **The CP1610's instructions**, over a table of 17 values, with each flag set and clear : 182,788 steps, compared with MAME's on 26th December 2026. The registers and flags differ in two things only. MAME keeps the status word's four undefined bits after RSWD, and we give 0. After NEGR of 0 we set the carry, as a subtraction does, and MAME doesn't.
- **The pictures of 197 cartridges**, after 300 frames and after 900, compared with MAME's dot by dot on 26th December 2026, with no key pressed. 185 are at least 97% the same both times, and about 155 exactly. Of the other 12, seven are animations or music caught at a slightly different moment (TRON Solar Sailer, Blockade Runner, Truckin', Sewer Sam, Beamrider, the demonstration cartridge, a Song Player), and five want the ECS's ROM (Mind Strike, Melody Blaster, Game Factory, both World Series Baseballs).
- **The sound of 197 cartridges**, for 25 seconds with no key pressed, compared with MAME's on 26th December 2026. 138 are quiet in both. Of the 59 that aren't, 53 match closely (over 0.95 of 1, by how loud each pitch is). Mind Strike wants the ECS's ROM. The other five are Scooby Doo's Maze Chase, Magic Carousel, Groovy, a Song Player and a demonstration : ours is louder, or plays where MAME is silent. In Scooby Doo and the Song Player, MAME's copy of the game never turns the volume up, so it isn't the sound chip that differs. Why isn't known.
- **Compared with MAME**, instruction by instruction : Brickout, Snafu, Space Battle, Q-bert, Safecracker and TRON Deadly Discs. Snafu was compared again on 25th December : 200 frames, no differences.
- **The Song Player's** sound was the same as MAME's, but about twice as loud.
- **B-17 Bomber, Bomb Squad and Space Spartans** : their speech was the same as jzIntv's, sample for sample. The owner heard B-17 Bomber speak on the board, on 20th December.
- **Cartridges that write where there is nothing**, or to ROM : `development/badwrites.md`.
