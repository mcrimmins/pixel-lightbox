// Lightbox pixel grid: 16x16 cells, 10 mm pitch, for a 185 x 185 mm box
// Sits between the LED matrix (z = 0) and the diffuser (z = depth).
// Print with the diffuser side (flange) down on the bed.

/* [Main] */
part        = "full";   // ["full", "test", "quadrant"]
quad        = 0;        // [0:3] which quarter, when part = "quadrant"
depth       = 20;       // mm, LED surface to diffuser
n           = 16;       // cells per side
pitch       = 10;       // mm, LED spacing
wall        = 1.0;      // mm, grid wall thickness
box_inner   = 185;      // mm, inside of the wooden frame
clearance   = 0.5;      // mm, gap per side so it drops in

/* [Border] */
flange      = 1.6;      // mm, solid border plate on the diffuser side
rim         = 1.6;      // mm, outer rim wall thickness

/* [Capacitor relief] */
// Notches in the walls that run along X, centred on each LED column,
// so the walls clear the small "104" capacitor beside each LED.
notch_w     = 5.0;      // mm
notch_h     = 1.4;      // mm, from the LED (z = 0) side
notches     = true;

/* [Test tile] */
test_n      = 4;        // cells per side for the test tile
test_depth  = 10;       // mm

$fn = 24;
grid  = n * pitch;                    // 160 mm
outer = box_inner - 2 * clearance;    // 184 mm

module walls(cells, d) {
    g = cells * pitch;
    // walls along Y (no notches)
    for (i = [0 : cells])
        translate([-g/2 + i*pitch - wall/2, -g/2 - wall/2, 0])
            cube([wall, g + wall, d]);
    // walls along X (with capacitor notches)
    for (i = [0 : cells])
        difference() {
            translate([-g/2 - wall/2, -g/2 + i*pitch - wall/2, 0])
                cube([g + wall, wall, d]);
            if (notches)
                for (j = [0 : cells - 1])
                    translate([-g/2 + (j + 0.5)*pitch - notch_w/2,
                               -g/2 + i*pitch - wall, -0.01])
                        cube([notch_w, 2*wall, notch_h + 0.01]);
        }
}

module border(d) {
    // solid mask plate from the grid edge to the box wall, diffuser side
    translate([0, 0, d - flange])
        difference() {
            translate([-outer/2, -outer/2, 0]) cube([outer, outer, flange]);
            translate([-grid/2, -grid/2, -1]) cube([grid, grid, flange + 2]);
        }
    // outer rim, full depth, centres the grid in the frame
    difference() {
        translate([-outer/2, -outer/2, 0]) cube([outer, outer, d]);
        translate([-outer/2 + rim, -outer/2 + rim, -1])
            cube([outer - 2*rim, outer - 2*rim, d + 2]);
    }
}

module full_grid() {
    union() { walls(n, depth); border(depth); }
}

if (part == "full") {
    full_grid();
} else if (part == "test") {
    walls(test_n, test_depth);
} else if (part == "quadrant") {
    // One quarter, for beds smaller than 185 mm. Render quad = 0, 1, 2, 3
    // and print all four (each is a different piece because of the
    // capacitor notches). The centre walls are split in half, so the
    // glued seams come out at full wall thickness.
    qx = (quad == 1 || quad == 2) ? 0 : -outer/2 - 1;
    qy = (quad >= 2) ? 0 : -outer/2 - 1;
    intersection() {
        full_grid();
        translate([qx, qy, -1]) cube([outer/2 + 1, outer/2 + 1, depth + 2]);
    }
}
