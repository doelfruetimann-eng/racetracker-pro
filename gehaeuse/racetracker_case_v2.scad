// TBS RaceTracker Pro — Gehäuse v2 Hochkant
// Waveshare ESP32-C6 1.47" Display
// PCB: 65 x 26 mm, Display oben

// === PARAMETERS ===
pcb_w = 26;        // PCB Breite
pcb_h = 65;        // PCB Höhe
pcb_t = 1.6;       // PCB Dicke
wall = 1.8;        // Wandstärke
tol = 0.3;         // Toleranz
bottom_t = 1.5;    // Bodendicke
pcb_z = 1.5;       // PCB Höhe über Boden (Stützböcke)

// Display Fenster
disp_w = 17.5;     // Display Breite (1.47" → ~17.5mm)
disp_h = 32.9;     // Display Höhe
disp_x_off = (pcb_w - disp_w) / 2;  // Zentriert
disp_y_off = pcb_h - disp_h - 5;    // 5mm vom oberen Rand

// USB-C
usbc_w = 9.2;
usbc_h = 3.5;
usbc_y = pcb_h;    // Oben

// LED
led_d = 3.5;       // LED Durchmesser
led_x = pcb_w / 2; // Zentriert
led_y = disp_y_off - 6; // Unter dem Display

// Gesamtmasse
inner_w = pcb_w + tol * 2;
inner_h = pcb_h + tol * 2;
inner_d = pcb_t + pcb_z + 3; // Tiefe innen

outer_w = inner_w + wall * 2;
outer_h = inner_h + wall * 2;
outer_d = inner_d + bottom_t;

// Bezel
bezel_depth = 2;

// Snap hooks
snap_w = 3;
snap_d = 0.6;

// ===== UNTERTEIL =====
module unterteil() {
    difference() {
        // Äussere Hülle
        hull() {
            for (x = [1.5, outer_w - 1.5])
            for (y = [1.5, outer_h - 1.5])
                translate([x, y, 0])
                    cylinder(r=1.5, h=outer_d, $fn=20);
        }

        // Innerer Hohlraum
        translate([wall, wall, bottom_t])
            cube([inner_w, inner_h, inner_d + 1]);

        // Display-Fenster mit Bezel
        translate([wall + tol + disp_x_off, wall + tol + disp_y_off, -0.1])
            cube([disp_w, disp_h, bottom_t + 0.2]);

        // Bezel-Vertiefung (aussen grösser)
        translate([wall + tol + disp_x_off - 1, wall + tol + disp_y_off - 1, -0.1])
            cube([disp_w + 2, disp_h + 2, bezel_depth]);

        // USB-C Öffnung oben
        translate([(outer_w - usbc_w) / 2, outer_h - wall - 0.1, bottom_t + pcb_z])
            cube([usbc_w, wall + 0.2, usbc_h]);

        // LED Öffnung
        translate([wall + tol + led_x, wall + tol + led_y, -0.1])
            cylinder(d=led_d, h=bottom_t + 0.2, $fn=20);

        // Snap-Hook Nuten
        for (x = [wall/2, outer_w - wall/2])
            for (y = [outer_h * 0.3, outer_h * 0.7])
                translate([x - snap_w/2, y - snap_w/2, outer_d - 3])
                    cube([snap_w, snap_w, 3.1]);
    }

    // PCB Stützböcke
    for (dx = [3, pcb_w - 3])
    for (dy = [5, pcb_h - 5])
        translate([wall + tol + dx, wall + tol + dy, bottom_t])
            difference() {
                cylinder(d=3.5, h=pcb_z, $fn=20);
                cylinder(d=1.8, h=pcb_z + 0.1, $fn=16); // M2 Loch
            }

    // Prägung
    translate([outer_w / 2, 3, 0])
        linear_extrude(0.4)
            text("ESP32-C6", size=3, halign="center", $fn=20);
}

// ===== DECKEL =====
module deckel() {
    lid_t = 1.2;

    difference() {
        // Äussere Form
        hull() {
            for (x = [1.5, outer_w - 1.5])
            for (y = [1.5, outer_h - 1.5])
                translate([x, y, 0])
                    cylinder(r=1.5, h=lid_t, $fn=20);
        }
    }

    // Innerer Rand (Einrastkante)
    difference() {
        translate([wall + 0.2, wall + 0.2, lid_t])
            cube([inner_w - 0.4, inner_h - 0.4, 2]);
        translate([wall + 0.8, wall + 0.8, lid_t - 0.1])
            cube([inner_w - 1.6, inner_h - 1.6, 2.2]);
    }

    // Snap Hooks
    for (x = [wall/2, outer_w - wall/2])
    for (y = [outer_h * 0.3, outer_h * 0.7])
        translate([x, y, lid_t])
            cube([snap_w - 0.2, snap_w - 0.2, 2], center=true);

    // Gravur
    translate([outer_w / 2, outer_h * 0.7, 0])
        linear_extrude(0.3)
            text("RACETRACKER", size=3, halign="center", font="Arial:style=Bold", $fn=20);
    translate([outer_w / 2, outer_h * 0.7 - 5, 0])
        linear_extrude(0.3)
            text("PRO", size=4, halign="center", font="Arial:style=Bold", $fn=20);

    // Deko-Rahmen
    difference() {
        translate([2, 2, 0]) cube([outer_w - 4, outer_h - 4, 0.3]);
        translate([3, 3, -0.1]) cube([outer_w - 6, outer_h - 6, 0.5]);
    }
}

// ===== RENDER =====
// Unterteil
unterteil();

// Deckel daneben
translate([outer_w + 10, 0, 0])
    deckel();
