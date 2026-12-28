# Ephone Handset Model

## Source files

- phone.obj: low-poly smartphone geometry.
- phone.mtl: material definitions for the OBJ.
 
## Coordinate convention

- Units are centimeters.
- Origin is the geometric center of the phone body.
- +Y points toward the earpiece/top.
- +Z points outward from the display/front.
- The display is on the +Z side; rear camera elements are on the -Z side.
- Approximate body envelope: 7.8 cm wide, 15.6 cm tall, 0.8 cm thick, excluding protruding controls/camera.

The model is deliberately authored in handset-local coordinates. The final Bedrock renderer must apply its own measured hand-space transform and centimeter-to-world conversion. No Bedrock offsets, render function addresses, or hand transforms are encoded here.

## Validation status

This is a source mesh for import/review in Blender or another OBJ editor. It is not yet rendered by the native mod and does not yet attach to the offhand or third-person player model. The material colors are base materials; a dedicated screen texture and lighting/material integration remain future work.
