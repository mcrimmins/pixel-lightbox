// Corner cleat for the lightbox back cover. Print 4 (the part is symmetric,
// so the same piece fits every corner).
// Screws into the two box walls at a corner; two magnet pockets in the back face
// holds the back cover. Set it back from the box's rear edge by the cover
// thickness so the cover sits flush.
//
// Coordinates: the two box walls are the planes x = 0 and y = 0;
// z = 0 is the front face (toward the LEDs), z = height is the back face
// (toward the cover, magnet side).

arm        = 34;    // mm, length along each wall
thick      = 7;     // mm, arm thickness out from the wall
fill       = 26;    // mm, corner fill (x + y <= fill) that seats the magnet
height     = 15;    // mm, front-to-back depth
relief     = 2;     // mm, chamfer at the wall corner to clear glue fillets

magnet_d   = 6.25;  // mm, pocket for 6 x 1.7 mm disc magnets (press fit + glue)
magnet_h   = 3.5;   // mm, deep enough for two magnets stacked
// two pockets per cleat, [distance from x = 0 wall, distance from y = 0 wall]
magnet_pos = [[13, 7], [7, 13]];

screw_d    = 3.4;   // mm, clearance for #4 / M3 wood screw
head_d     = 7.5;   // mm, countersink diameter
screw_pos  = 26;    // mm, hole centre from the corner along each arm

$fn = 48;

module footprint() {
    difference() {
        union() {
            square([arm, thick]);
            square([thick, arm]);
            polygon([[0,0], [fill,0], [0,fill]]);
        }
        polygon([[0,0], [relief,0], [0,relief]]);
    }
}

module screw_hole() {
    // along +y from the wall (y = 0) out through the arm, countersunk
    // on the inner face (y = thick)
    rotate([-90, 0, 0]) {
        translate([0, 0, -1]) cylinder(d = screw_d, h = thick + 2);
        translate([0, 0, thick - head_d/2]) cylinder(d1 = 0, d2 = head_d + 0.01, h = head_d/2 + 0.01);
    }
}

difference() {
    linear_extrude(height) footprint();
    // magnet pockets in the back face
    for (p = magnet_pos)
        translate([p[0], p[1], height - magnet_h])
            cylinder(d = magnet_d, h = magnet_h + 1);
    // screw into the y = 0 wall
    translate([screw_pos, 0, height/2]) screw_hole();
    // screw into the x = 0 wall (mirror of the above)
    translate([0, screw_pos, height/2]) mirror([1, -1, 0]) screw_hole();
}
