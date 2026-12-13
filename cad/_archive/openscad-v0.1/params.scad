// Givens of specs/module-cad-openscad-SPEC.md v0.1, one variable per G-id (C10, AC-12).
// Units mm (C6). Frame A1: origin at the active-area centre on the panel front face,
// +X right and +Y up in the front view (FPC at -Y), +Z toward the viewer.
// Nominal values only; the +/- tolerances are recorded in the comments, not applied (C7).
// Plain literals only: check.py reads this file back.
//
// Left out: G9 (drawing tolerance +/-0.20, not applied), G22, G24, G32 (dropped by the spec),
// G33 (a statement, no value: KeepOut_Back reaches the 9-pin block's back face).

// --- panel ---
G1_glass_x                  = 31.80;   // +/-0.1
G2_glass_y                  = 37.32;   // +/-0.1
G3_panel_t                  = 0.85;    // +/-0.15
G4_aa_x                     = 27.00;
G4_aa_y                     = 27.00;
G5_aa_to_glass_top          = 2.40;
G6_aa_to_glass_side         = 2.40;
G7_aa_to_glass_bottom       = 7.92;
G8_glass_x_half             = 15.90;
G8_glass_y_top              = 15.90;
G8_glass_y_bottom           = -21.42;
G23_ledge_y                 = 3.54;

// --- FPC ---
G10_fpc_len                 = 14.30;   // +/-0.3, glass bottom edge to tail end, unfolded
G11_fpc_w_at_contacts       = 12.50;   // +/-0.1
G12_fpc_to_glass_right      = 9.59;    // +/-0.3
G13_pin_count               = 24;
G13_pin_pitch               = 0.50;
G14_pin_span                = 11.50;   // +/-0.1
G15_pin_w                   = 0.30;    // +/-0.03
G16_pin_len                 = 3.20;    // +/-0.2
G17_pin1_x_sign             = -1;      // pin 1 is at -X
G18_fpc_stiffened_t         = 0.30;    // +/-0.03
G19_stiffener_len           = 6.00;    // +/-0.3, PI, opposite the contacts
G20_fpc_t                   = 0.10;
G21_fpc_w                   = 12.50;
G38_fpc_x_min               = -6.19;
G38_fpc_x_max               = 6.31;
G38_pin1_x                  = -5.69;
G38_pin24_x                 = 5.81;
G39_stiffener_w             = 12.50;
G39_stiffener_t             = 0.20;
G39_stiffener_y_min         = -24.78;
G39_stiffener_y_max         = -18.78;
G40_pin_t                   = 0.035;

// --- driver PCB ---
G25_pcb_x                   = 33.00;   // +/-0.3
G25_pcb_y                   = 48.00;   // +/-0.3
G26_pcb_corner_r            = 2.50;
G27_margin_x                = 0.60;
G27_margin_y                = 5.34;
G27_pcb_y_top               = 21.24;
G27_pcb_y_bottom            = -26.76;
G28_front_to_pcb_back       = 2.75;
G28_tape_gap                = 0.30;
G29_hole_d                  = 2.50;
G29_hole_inset              = 2.50;
G29_hole_x                  = 14.00;
G29_hole_y_top              = 18.74;
G29_hole_y_bottom           = -24.26;
G35_notch_w                 = 16.50;
G35_notch_d                 = 2.00;
G37_pcb_t                   = 1.60;

// --- connector blocks ---
G30_conn_x                  = 16.50;
G30_conn_y                  = 4.60;
G30_outer_face_inset        = 3.70;
G30_back_from_pcb_front     = 5.20;
G30_off_pcb_back            = 3.60;
G31_conn_x                  = 16.50;
G31_conn_y                  = 4.60;
G31_back_from_pcb_front     = 5.20;
G31_off_pcb_back            = 3.60;

// --- fold and spacers ---
G34_fold_past_notch         = 2.00;
G34_fold_outer_y            = -26.76;
G36_spacer_af               = 5.00;    // across flats
G36_spacer_bore             = 2.50;
G36_spacer_len              = 6.00;
