#!/bin/bash
# 부품 STL 전부 만들기 : bash export.sh   (OpenSCAD 2021+, python3 numpy 필요)
cd "$(dirname "$0")"
mkdir -p stl
PARTS="base_plate lower_bay back_panel upper_body lid disp_frame servo_mount disp_spacer disc hopper payout chute_base chute_cover drop_test lamp_cap cds_cap intake_mount star_wheel wheel_test pins coins wheel_plug start_plunger ring_diffuser"
for p in $PARTS; do
  echo "== $p"
  openscad -q -D "PART=\"$p\"" -o "stl/_raw_$p.stl" roulette.scad || exit 1
  python3 fix_stl.py "stl/_raw_$p.stl" "stl/$p.stl" && rm "stl/_raw_$p.stl"
done
