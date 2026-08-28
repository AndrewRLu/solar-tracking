# Self-Folding Solar Tracking System

An autonomous solar tracking and stowing system engineered to maximize energy capture while protecting the solar array. Our system combines a 2-DOF rotation mechanism with dynamic 360° software tracking, a rack-and-pinion translational mechanism for mechanical folding/stowage, and a 4-quadrant photodiode sensing array.

This **group project** sought to enhance energy stability and socioeconomic resilience across communities in the Horn of Africa through optimized solar mini-grids.

<p align="center">
  <img src="assets/panels.png">
</p>

<table align="center">
  <tr>
    <td align="center" valign="bottom">
      <img src="assets/track.gif" height="300"><br>
      <b>Tracking</b>
    </td>
    <td align="center" valign="bottom">
      <img src="assets/fold.gif" height="300"><br>
      <b>Folding</b>
    </td>
  </tr>
</table>

<p align="center">
  <img src="assets/systems.png">
</p>



This project utilized:
* Arduino MEGA 2560
* 4x SG90 180 micro servo motors
* 4x photoresistors
* Stepper Motor Nema 17, Stepper Motor Driver A4988
* 3D-printed/laser cut rack-and-pinion and solar panel components

## Solar Tracking

### Continuous 360° Tracking Workaround

Because the hardware uses two limited-range (180°) servos, full 360° yaw tracking requires a software flip mechanism across two 180° "hemispheres."

#### 1. Pitch Inversion at Yaw Limits
A solar panel never needs to point at the ground. When the yaw servo hits a limit (0° or 180°), the system toggles into the opposite hemisphere by **inverting the pitch angle**:

$$
\text{Pitch}_{\text{new}} = 180^{\circ} - \text{Pitch}_{\text{old}}
$$

*e.g.,* $30^{\circ} \rightarrow 150^{\circ}$*, or* $140^{\circ} \rightarrow 40^{\circ}$

This allows the panel to physically face the same region of sky while sweeping the remaining 180° of the yaw axis.

#### 2. Photoresistor & Direction Inversion
Because the panel physically flips upside down relative to its starting orientation:
* **Sensor Polarity:** The physical orientation of the photoresistors swaps relative to the yaw axis, so sensor error readings are inverted when switching hemispheres.
* **Non-Standard Axis Definition:** In this codebase, "positive pitch" and "positive yaw" do not refer to standard spatial vectors. Instead, they strictly denote the direction of motion when increasing the raw written servo angle values.

## Folding Mechanism

The rack-and-pinion translational retracts the solar array into a protective stowed position. This prevents the sensitive panel surfaces from heavy dust, sand accumulation, and extreme weather, thus reducing long-term maintenance needs and extending equipment lifespan in desert environments.
