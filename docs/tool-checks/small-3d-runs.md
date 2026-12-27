# Small 3D runs of the sample arm

Real runs in full 3D, made on 27 December 2026 to replace drawn pictures in the
[mockup](../interfaces/gui.md). The arm is made from simple shapes, so the values show that
the tools work together on one body. They are not predictions about a person.

| Subject | Tool | Size | Result | Check |
|---|---|---|---|---|
| Five muscles pulling, ends held | FEBio 4.13 | 5 730 to 6 820 curved tetrahedra each | Biceps 48 N, brachialis 58.5 N, triceps 13.8 N, forearm 3.2 and 2.6 N | Forces at both ends of each muscle agree |
| Fingertip pressed on a table | FEBio 4.13 | 8 950 elements | 0.15 N at 0.6 mm, about 27 kPa | Finger and table forces agree. 62 % above the simple Hertz formula. A thin pad with a held top should be higher, about 69 % by the published thin-layer formula |
| Heat in tissue | FEniCSx | Tetrahedra | Skin 26 to 33 °C in a 22 °C room | Heat made equals heat leaving, 9.45 W |
| Vibration of the bones | FEniCSx, SLEPc | Tetrahedra | 53, 54, 164, and 243 Hz | None independent yet |
| Wind at 1 m/s | OpenFOAM 2412 | 216 849 cells | Slow air behind the arm | OpenFOAM's mesh check passes. Drag is steady to four digits, but the solver's pressure residual is still 0.006 |
| Warm air | OpenFOAM 2412 | 216 849 cells | Air rises at up to 0.25 m/s | Six seconds only, not yet steady |
| Dust, 1 240 grains of 60 µm | Our own path calculation in the solved air | | 13 touch the arm | None independent yet |
| Alarm in a room | PFFDTD | 7 016 listening points, up to 1 200 Hz | 76 dB at the left ear | Arrival time fits distance within 0.2 % |

## Limits

- Each subject ran alone. Skin temperature was given to the air run, not exchanged with it.
- The biceps run stopped at 99.8 % of its last step, because the time step had become too
  small. The last saved state is used.
- No mesh was refined to see whether the answer changes.
- Everything ran on four processor cores, most in under four minutes.

## Troubles to avoid

| Trouble | Cure |
|---|---|
| ParaView's library drew straight flow lines through the arm in the OpenFOAM mesh | Follow the air with small steps, reading the speed at each point. Always compare flow lines with the speed field |
| Fingertip contact failed on a finger made of coarse tetrahedra | Use a smooth tip with fine elements where it touches |
| PFFDTD stops, or gives wrong values, if a listening point touches a solid | Keep points away from walls and tables |
| PFFDTD's sound file is stored in another order than its point list | Apply the stored order once only. Its own output is already in order |
| 7 016 listening points made a file of several gigabytes | Save fewer points or a shorter time, and delete the raw file |
| OpenFOAM reads `word(` as one word | Put a space before the bracket |
