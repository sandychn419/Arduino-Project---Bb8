# BB-8 Head Magnet Pull: Problem & Solutions

Status: Dec 9, 2026. Written for teammates and AI assistants picking up this problem.

## 1. System overview
- **Body:** a 3D-printed sphere made of two hemispheres, printed in Bambu PLA Basic on a Bambu Lab P1S with a 0.4 mm nozzle.
- **Drive:** an Arduino UNO R4 WiFi, an L298N driver, and 2× TT gear motors with VEX 2.75 in traction wheels. The wheels ride on the **inside** of the sphere.
- **Mast:** a mast post (threaded, v9) on the chassis holds the **Mast Cap v8**, which sits just under the inner top of the sphere.
- **Head:** the Head Plain Base plus the Head Plain Dome. It sits on top of the sphere, held only by magnets through the shell.
- **Magnets:** 3 stacks of 3× 10×3 mm discs on each side, in 10.7 mm cups on a 37 mm circle.
  - In the cap, the N (marked) face points up toward the shell.
  - In the head, the S face points down toward the ball.
  - The head base has 3 skid bumps (about 0.56 mm) that touch the ball.
- **Project rules:**
  - Joints use M3 bolts and nuts only. No glue or tape in joints; CA glue is allowed only to hold magnets in cups.
  - PLA only. Don't buy new parts unless the owner approves.
  - Reprint only the parts that change.

## 2. The problem
The head doesn't stay on. Through the original shell, the magnet pull is too weak.

**Key observation from the owner:** if the thin head dome is placed between the mast cap and the head magnets, the head holds well. That means:
- The magnets and their polarity are fine (no flipped stack).
- The problem is purely **distance** between the magnet stacks.

## 3. Gap budget (original design, measured from CAD)
| Contributor | mm |
|---|---|
| Shell wall (original) | 7.94 (outer r 114.3, inner r 106.3, sphere 228.6 mm) |
| Air gap from mast cap to inner shell | about 2.5 (about 1.0 worst case when the chassis tilts) |
| Air gap from head base to outer shell (skid bumps) | about 0.6 |
| Plastic over the magnets in the cups (both sides) | about 1 |
| **Total magnet-to-magnet gap** | **about 12.3** |

Pull between magnets falls off very steeply with distance, so every mm removed matters a lot.

## 4. Reference build
Thingiverse thing:2749613 (DIY Machines BB-8). The files were measured from the archived zip.
- Shell wall **2.0 mm**, sphere 195 mm.
- The seam is a friction tongue-and-groove, plus tape according to the build video.
- The head is half a styrofoam ball (very light) with 6×3 mm magnets.
- **Takeaway:** it works because the shell is thin **and** the head is extremely light. Its seam method (friction plus tape) breaks our rules.

## 5. Options evaluated
| # | Option | Result | Status |
|---|---|---|---|
| A | Thin the shell from the **inside** (keep the outer diameter) | **Worse.** The wheels ride on the inner wall, so the chassis and cap drop. The gap goes from 12.3 to about 18.3 mm, about 0.37× the pull. | Rejected |
| B | Thin the shell from the **outside** to 2–3 mm (keep the inner r 106.3) | Best gain (2 mm: gap about 6.3 mm, about 3.6×). But the twist-lock seam and flush bolts can't fit in 2–3 mm without an inner or outer ridge. | Rejected |
| C | **5 mm shell from the outside, new lap seam with 8 flush M3×4 countersunk screws and sunk nuts** | Gap about 9.3 mm, **about 1.8×** today. The inside and outside stay smooth. | **Chosen and in progress** |
| D | Socket-head bolts, 6.5 mm wall plus nuts | Gap about 10.8 mm, about 1.3×. | Rejected (owner will buy countersunk screws) |
| E | Socket-head bolts self-tapped into plastic, no nuts | Not fully evaluated. | Dropped |

Pull ratios come from a simple magnet model. Trust the ratios more than absolute forces.

### Chosen design (C) details
- Inner r 106.3 mm (unchanged: the chassis, wheels and cap fit as before). Outer r 111.3 mm, sphere **222.6 mm**.
- **Lap seam:** the top half's outer lip slides over the bottom half's inner lip for 12 mm.
  - Outer lip about 1.8 mm, inner lip about 3.0 mm.
  - 8 screws, one every 45°.
  - The countersunk heads sit flush outside, and the nuts sit flush in hex pockets inside. The floor under each nut is about 0.55 mm, so tighten snug, not hard.
  - The steps are angled at 45°, so it prints rim-down with no supports.
- **Hardware:** 8× M3×4 countersunk (DIN 7991 / ISO 10642) and 8× M3 nuts. M3×5 or ×6 also work if you file the tips flush.
- **Print:** 5 wall loops, Textured PEI, keep the brim.
  - Top half: 7 h 37 m, 405 g.
  - Bottom half: 7 h 04 m, 369 g.
- **Head base:** the existing one, with glued magnets, is **kept**. It rests on its skid bumps, so there's no extra gap on the smaller ball. The head just sits 3 mm lower.
- **Test plate first** (1 h 05 m, 50 g):
  - A 3 mm magnet patch, plus a 2 mm overlay that brings it to the real 5 mm.
  - Seam test arcs for one screw and nut.

## 6. Further ways to increase pull (no purchases)
Ranked by expected impact:
1. **Spring-loaded mast cap that rides the inner shell.** Pen springs push the cap up onto smooth printed bumps, with wax for low friction. This removes most of the 2.5 mm air gap. It's the standard approach in real BB-8 builds. Expected gap about 7 mm with the 5 mm shell, roughly 3× today.
2. **Thinner cup floors in the reprinted cap.** About 0.4 mm of plastic over the magnets instead of about 1 mm.
3. **Shim the existing mast cap up** 0.5 mm at a time, max about 1–1.5 mm, as long as it doesn't rub on tilt. About 2.5× with the 5 mm shell.
4. **Lighter head dome.** Reprint with 2 walls and 5–10% infill, or use a styrofoam half-ball like the reference. Less weight means less pull is needed.
5. **Lower friction.** Wax the head's skid bumps and the outside of the ball. Heads often fall off from sideways drag, not from too little vertical pull.
6. **4 mm shell** with countersunk screws self-tapped into the inner lip (no nuts). Saves about 1 mm more, but the seam is weaker.
7. **Steel backing** (washer or scrap) behind each magnet stack. A modest gain, not measured.

Rough combined estimates: 1+2 with the 5 mm shell give about 6.5 mm, roughly 3–3.5×. Adding 6 gives about 5.5 mm, roughly 4×.

## 7. Plan / next actions
1. Buy 8× M3×4 countersunk screws.
2. Print the test plate and check the pull with the 5 mm patch plus overlay, and the screw fit.
3. Print the v2 top and bottom hemispheres (`BB-8 Shell v2 - ... - Print Ready.3mf`), **not** the old 8 mm plates.
4. Assemble and test the head.
5. If it's still weak: shim the cap, lighten the dome, add wax, and then consider the spring-loaded cap (option 1).

## 8. Files (owner's Mac, project folder `Arduino Project - Bb8/`)
- `BB8 Body/Body Hemisphere Top - Joints.stl` and `BB8 Body/Body Hemisphere Bottom.stl`: v2, 5 mm.
- `BB8 Body/Test - Magnet Patch 3mm.stl`
- `Capstone CAD/STEP Solids/BB-8 - Body Hemisphere Top - Joints.step` and `... Bottom.step`: v2.
- `~/Downloads/BB-8 Shell v2 - Top Hemisphere / Bottom Hemisphere / Test Pieces - Print Ready.3mf`
- **Stale:** `BB8 Body/Body Hemisphere Top/Bottom - Print Ready.3mf` (old 8 mm) and `Capstone CAD/STEP Solids/BB-8 - Final Assembly (printed parts).step` (built from the old shell).

## 9. Open questions
- Is the real tilt clearance between the cap and the shell measured on the physical robot, or only from CAD?
- How much does the head weigh? Measuring it would allow an actual pull-vs-weight safety factor (target ≥ 1.8).
- Are there spare 10×3 magnets for taller stacks?
