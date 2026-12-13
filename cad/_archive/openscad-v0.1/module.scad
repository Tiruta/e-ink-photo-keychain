// Waveshare 1.54" e-Paper Module (E): reference model, specs/module-cad-openscad-SPEC.md v0.1.
// All dimensions come from params.scad (one variable per G-id).
//
//   openscad.com -o out.stl module.scad                    -> the assembly
//   openscad.com -o out.stl -D part="PCB" module.scad      -> one part (C5)
//   openscad.com -o out.stl -D pair=["PCB","FPC"] ...      -> overlap of two parts (AC-11)

include <params.scad>

part = "";
pair = [];

$fn  = 128;    // C19: corners, holes, bore, bend
aa_t = 0.05;   // C11: depth of the Panel_AA body
eps  = 0.1;    // C19: cutter overrun

// ---------------------------------------------------------------- derived
ledge_y_top = G8_glass_y_bottom + G23_ledge_y;                  // -17.88

pcb_z_back  = -G28_front_to_pcb_back;                           // -2.75
pcb_z_front = pcb_z_back + G37_pcb_t;                           // -1.15
notch_y     = G27_pcb_y_bottom + G35_notch_d;                   // -24.76

conn_fpc_y0 = G27_pcb_y_bottom + G30_outer_face_inset;          // -23.06
conn_fpc_z0 = pcb_z_front - G30_back_from_pcb_front;            // -6.35
conn_9_y0   = G27_pcb_y_top - G31_conn_y;                       // 16.64
conn_9_z0   = pcb_z_front - G31_back_from_pcb_front;            // -6.35

// TL, TR, BL, BR
hole_pos = [[-G29_hole_x, G29_hole_y_top],    [G29_hole_x, G29_hole_y_top],
            [-G29_hole_x, G29_hole_y_bottom], [G29_hole_x, G29_hole_y_bottom]];

// FPC fold (C12). Z levels: top run behind the glass, return run behind the PCB.
fpc_z0 = -G3_panel_t;                    // top run, face against the glass back plane
fpc_z1 = fpc_z0 - G20_fpc_t;             // top run, other face
fpc_z2 = pcb_z_back;                     // return run, PCB-facing face
fpc_z3 = fpc_z2 - G20_fpc_t;             // return run, face away from the PCB

bend_r_out = (fpc_z0 - fpc_z3) / 2;      // 1.00
bend_r_in  = bend_r_out - G20_fpc_t;     // 0.90
bend_r_mid = bend_r_out - G20_fpc_t / 2; // 0.95, centreline
bend_cz    = (fpc_z0 + fpc_z3) / 2;      // -1.85
bend_cy    = G34_fold_outer_y + bend_r_out;                     // -25.76
bend_n     = $fn / 2;                    // segments in 180 degrees

fpc_len_top  = G8_glass_y_bottom - bend_cy;                     // 4.34
fpc_len_bend = PI * bend_r_mid;                                 // 2.9845
fpc_len_back = G10_fpc_len - fpc_len_top - fpc_len_bend;        // 6.9755
fpc_tail_y   = bend_cy + fpc_len_back;                          // -18.7845
insertion    = fpc_tail_y - conn_fpc_y0;                        // 4.2755

function pin_x(i) = G38_pin1_x + i * G13_pin_pitch;

// ---------------------------------------------------------------- consistency of the Givens
module same(a, b, what) assert(abs(a - b) < 0.0001, str("Givens disagree: ", what, " ", a, " vs ", b));

same(G6_aa_to_glass_side, (G1_glass_x - G4_aa_x) / 2, "G6");
same(G7_aa_to_glass_bottom, G2_glass_y - G5_aa_to_glass_top - G4_aa_y, "G7");
same(G8_glass_x_half, G1_glass_x / 2, "G8 x");
same(G8_glass_y_top, G4_aa_y / 2 + G5_aa_to_glass_top, "G8 top");
same(G8_glass_y_bottom, G8_glass_y_top - G2_glass_y, "G8 bottom");
same(G11_fpc_w_at_contacts, G21_fpc_w, "G11/G21");
same(G38_fpc_x_max, G8_glass_x_half - G12_fpc_to_glass_right, "G12/G38");
same(G38_fpc_x_max - G38_fpc_x_min, G21_fpc_w, "G38 width");
same(G14_pin_span, (G13_pin_count - 1) * G13_pin_pitch, "G14");
same(G38_pin1_x, (G38_fpc_x_min + G38_fpc_x_max) / 2 - G14_pin_span / 2, "G38 pin 1");
same(G38_pin24_x, pin_x(G13_pin_count - 1), "G38 pin 24");
assert(G38_pin1_x * G17_pin1_x_sign > 0, "G17: pin 1 must be at -X");
same(G39_stiffener_t, G18_fpc_stiffened_t - G20_fpc_t, "G39 thickness");
same(G39_stiffener_w, G21_fpc_w, "G39 width");
same(G39_stiffener_y_max - G39_stiffener_y_min, G19_stiffener_len, "G19/G39 length");
same(G27_margin_x, (G25_pcb_x - G1_glass_x) / 2, "G27 x margin");
same(G27_margin_y, (G25_pcb_y - G2_glass_y) / 2, "G27 y margin");
same(G27_pcb_y_top, G8_glass_y_top + G27_margin_y, "G27 top");
same(G27_pcb_y_bottom, G27_pcb_y_top - G25_pcb_y, "G27 bottom");
same(G28_tape_gap, G28_front_to_pcb_back - G3_panel_t - G37_pcb_t, "G28 gap");
same(G29_hole_inset, G26_pcb_corner_r, "G29 concentric");
same(G29_hole_x, G25_pcb_x / 2 - G29_hole_inset, "G29 x");
same(G29_hole_y_top, G27_pcb_y_top - G29_hole_inset, "G29 top");
same(G29_hole_y_bottom, G27_pcb_y_bottom + G29_hole_inset, "G29 bottom");
same(G30_off_pcb_back, pcb_z_back - conn_fpc_z0, "G30 height");
same(G31_off_pcb_back, pcb_z_back - conn_9_z0, "G31 height");
same(G34_fold_outer_y, notch_y - G34_fold_past_notch, "G34");
assert(abs(fpc_tail_y - G39_stiffener_y_max) <= 0.01, "FPC tail end is not where G39 puts it");
assert(insertion >= G16_pin_len, "FPC insertion shorter than the contacts (AC-5)");

// ---------------------------------------------------------------- panel
module Panel_Glass() color([0.55, 0.55, 0.58])
    difference() {
        translate([-G8_glass_x_half, ledge_y_top, -G3_panel_t])
            cube([G1_glass_x, G8_glass_y_top - ledge_y_top, G3_panel_t]);
        translate([-G4_aa_x / 2, -G4_aa_y / 2, -aa_t])
            cube([G4_aa_x, G4_aa_y, aa_t + eps]);
    }

module Panel_Ledge() color([0.35, 0.35, 0.38])
    translate([-G8_glass_x_half, G8_glass_y_bottom, -G3_panel_t])
        cube([G1_glass_x, G23_ledge_y, G3_panel_t]);

module Panel_AA() color("White")
    translate([-G4_aa_x / 2, -G4_aa_y / 2, -aa_t])
        cube([G4_aa_x, G4_aa_y, aa_t]);

// ---------------------------------------------------------------- FPC
function bend_pt(r, a) = [bend_cy + r * cos(a), bend_cz + r * sin(a)];

// Side view of the folded FPC, drawn as [Y, Z]
module fpc_profile()
    polygon(concat(
        [[G8_glass_y_bottom, fpc_z0]],
        [for (i = [0 : bend_n]) bend_pt(bend_r_out, 90 + i * 180 / bend_n)],
        [[fpc_tail_y, fpc_z3], [fpc_tail_y, fpc_z2]],
        [for (i = [0 : bend_n]) bend_pt(bend_r_in, 270 - i * 180 / bend_n)],
        [[G8_glass_y_bottom, fpc_z1]]
    ));

module contact_box(i, over = 0)
    translate([pin_x(i) - G15_pin_w / 2, fpc_tail_y - G16_pin_len, fpc_z2 - G40_pin_t])
        cube([G15_pin_w, G16_pin_len + over, G40_pin_t + over]);

module FPC() color([1.0, 0.65, 0.0])
    difference() {
        translate([G38_fpc_x_min, 0, 0]) rotate([90, 0, 90])   // [Y, Z] profile, extruded along X
            linear_extrude(height = G21_fpc_w) fpc_profile();
        for (i = [0 : G13_pin_count - 1]) contact_box(i, eps); // pockets for the contacts (G40)
    }

module FPC_Stiffener() color([0.70, 0.45, 0.10])
    translate([G38_fpc_x_min, fpc_tail_y - G19_stiffener_len, fpc_z3 - G39_stiffener_t])
        cube([G39_stiffener_w, G19_stiffener_len, G39_stiffener_t]);

module FPC_Contacts() color([1.0, 0.85, 0.35])
    for (i = [0 : G13_pin_count - 1]) contact_box(i);

// ---------------------------------------------------------------- driver PCB
module pcb_outline_2d()
    difference() {
        hull()
            for (x = [-1, 1], y = [G27_pcb_y_bottom + G26_pcb_corner_r, G27_pcb_y_top - G26_pcb_corner_r])
                translate([x * (G25_pcb_x / 2 - G26_pcb_corner_r), y]) circle(r = G26_pcb_corner_r);
        translate([-G35_notch_w / 2, G27_pcb_y_bottom - eps]) square([G35_notch_w, G35_notch_d + eps]);
    }

// Dark green is a placeholder: the real board colour is not in the spec
module PCB() color([0.0, 0.35, 0.18])
    translate([0, 0, pcb_z_back]) linear_extrude(height = G37_pcb_t)
        difference() {
            pcb_outline_2d();
            for (p = hole_pos) translate(p) circle(d = G29_hole_d);
        }

module Conn_FPC24() color([0.92, 0.88, 0.76])
    translate([-G30_conn_x / 2, conn_fpc_y0, conn_fpc_z0])
        cube([G30_conn_x, G30_conn_y, pcb_z_back - conn_fpc_z0]);

module Conn_9pin() color([0.15, 0.15, 0.15])
    translate([-G31_conn_x / 2, conn_9_y0, conn_9_z0])
        cube([G31_conn_x, G31_conn_y, pcb_z_back - conn_9_z0]);

// C14, G33: PCB outline from the PCB back to the back face of the tallest part (the 9-pin block)
module KeepOut_Back() color([1.0, 0.0, 0.0, 0.25])
    translate([0, 0, conn_9_z0]) linear_extrude(height = pcb_z_back - conn_9_z0)
        pcb_outline_2d();

// ---------------------------------------------------------------- spacers
// $fn=6 puts corners on +/-X, so two flats are parallel to X (A4)
module spacer(p) color([0.80, 0.66, 0.30])
    translate([p[0], p[1], pcb_z_back - G36_spacer_len])
        linear_extrude(height = G36_spacer_len)
            difference() {
                circle(r = G36_spacer_af / 2 / cos(30), $fn = 6);
                circle(d = G36_spacer_bore);
            }

module Spacer_TL() spacer(hole_pos[0]);
module Spacer_TR() spacer(hole_pos[1]);
module Spacer_BL() spacer(hole_pos[2]);
module Spacer_BR() spacer(hole_pos[3]);

// ---------------------------------------------------------------- assembly and part selection
module module_assembly() {
    Panel_Glass();
    Panel_Ledge();
    Panel_AA();
    FPC();
    FPC_Stiffener();
    FPC_Contacts();
    PCB();
    Conn_FPC24();
    Conn_9pin();
    Spacer_TL();
    Spacer_TR();
    Spacer_BL();
    Spacer_BR();
    KeepOut_Back();   // last, so the transparent preview shows what is inside it
}

module part_by_name(n) {
    if      (n == "Panel_Glass")   Panel_Glass();
    else if (n == "Panel_Ledge")   Panel_Ledge();
    else if (n == "Panel_AA")      Panel_AA();
    else if (n == "FPC")           FPC();
    else if (n == "FPC_Stiffener") FPC_Stiffener();
    else if (n == "FPC_Contacts")  FPC_Contacts();
    else if (n == "PCB")           PCB();
    else if (n == "Conn_FPC24")    Conn_FPC24();
    else if (n == "Conn_9pin")     Conn_9pin();
    else if (n == "KeepOut_Back")  KeepOut_Back();
    else if (n == "Spacer_TL")     Spacer_TL();
    else if (n == "Spacer_TR")     Spacer_TR();
    else if (n == "Spacer_BL")     Spacer_BL();
    else if (n == "Spacer_BR")     Spacer_BR();
    else assert(false, str("unknown part: ", n));
}

if (len(pair) == 2)
    intersection() {
        part_by_name(pair[0]);
        part_by_name(pair[1]);
    }
else if (part == "")
    module_assembly();
else
    part_by_name(part);
