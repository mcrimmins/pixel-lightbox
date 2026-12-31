// Backing plate: presses the LED matrix flat against the pixel grid.
// A ring on its front face drops into the channel between the grid's
// outermost wall and its rim, so plate, matrix and grid stay aligned.
// Print back face down (ring pointing up), no supports.
//
// Coordinates: centred on the matrix. z = 0 is the back face,
// z = plate_t is the front face that touches the matrix.

plate      = 180;    // mm, outer size (fits inside the grid rim, 180.8)
plate_t    = 2.5;    // mm
ring_in    = 161.6;  // mm, inner size of the ring (grid outer wall is 161)
ring_h     = 6;      // mm, how far the ring reaches into the grid channel
ring_t     = 2;      // mm, ring wall thickness (hugs the grid's outer wall)

// Wire windows for the matrix solder pads, [x, y] centres in mm from the
// plate centre as seen from the back (+y = the edge nearest the pads).
// Estimated from a photo: pads at 40, 80 and 120 mm along one edge,
// about 40 mm in from it. Check before printing.
win        = [[-40, 40], [0, 40], [40, 40]];
win_w      = 28;     // mm
win_h      = 24;     // mm

// Vent holes on a 20 mm grid, skipped near the windows and leg pads
vent_d     = 10;
vent_step  = 20;
leg_pads   = [[-60,-60], [60,-60], [-60,60], [60,60]];  // keep solid for cover legs

$fn = 32;

function near_window(p) =
    len([for (w = win) if (abs(p[0]-w[0]) < win_w/2 + vent_d/2 + 3 &&
                           abs(p[1]-w[1]) < win_h/2 + vent_d/2 + 3) 1]) > 0;
function near_leg(p) =
    len([for (l = leg_pads) if (norm(p - l) < 12) 1]) > 0;

difference() {
    union() {
        translate([-plate/2, -plate/2, 0]) cube([plate, plate, plate_t]);
        // registration ring
        translate([0, 0, plate_t]) difference() {
            translate([-ring_in/2 - ring_t, -ring_in/2 - ring_t, 0])
                cube([ring_in + 2*ring_t, ring_in + 2*ring_t, ring_h]);
            translate([-ring_in/2, -ring_in/2, -1]) cube([ring_in, ring_in, ring_h + 2]);
        }
    }
    // wire windows
    for (w = win)
        translate([w[0] - win_w/2, w[1] - win_h/2, -1])
            cube([win_w, win_h, plate_t + 2]);
    // vents
    for (x = [-60 : vent_step : 60], y = [-60 : vent_step : 60])
        if (!near_window([x, y]) && !near_leg([x, y]))
            translate([x, y, -1]) cylinder(d = vent_d, h = plate_t + 2);
}
