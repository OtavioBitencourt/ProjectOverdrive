# Logitech G923 input setup

Investigated on 2026-10-04 with Unreal Engine 5.8.3 (the current project association), not the 5.6 version described in the earlier context.

## Cause and correction

The project enabled GameInputWindows and the steering wheel IMC used GameInput_RacingWheel keys. GameInput registered a RacingWheel callback, but its log did not show the connected G923. RawInput was not enabled in the project descriptor.

Enabled Epic's bundled RawInput plugin and added a device-specific configuration for the actual connected hardware: Logitech G HUB G923 Racing Wheel for Xbox One and PC, VID 0x046D / PID 0xC26E. After restarting the editor, LogRawInputWindows confirmed these IDs and successful device registration (Usage 4, UsagePage 1).

Measured using showdebug rawinput, with the user operating the physical controls:

| Control | RawInput array index | Emitted key | HID usage | Normalization |
| --- | --- | --- | --- | --- |
| Steering | 1 | GameInput_RacingWheel_Wheel | 48 (X) | bGamepadStick=True, range -1 to +1 |
| Brake | 3 | GameInput_RacingWheel_Brake | 50 (Z) | bInverted=True, Offset=1, range 0 to 1 |
| Throttle | 4 | GameInput_RacingWheel_Throttle | 49 (Y) | bInverted=True, Offset=1, range 0 to 1 |

Throttle measured 1 released / 0 fully pressed before normalization. Brake measured 1 released / approximately 0.30 under the applied pressure before normalization. Steering was observed changing around 0.5 before normalization. Axis numbers reflect the descriptor/order of this connected device; do not assume them for other G923 variants.

In this installed UE 5.8.3 source, RawInput.cpp registers GenericUSBController_Axis keys with GamepadKey only, without Axis1D. PlayerInput.cpp uses Key.IsAnalog() to process analog values; the GenericUSB values were visible in RawInput diagnostics but the Enhanced Input actions stayed zero. The final configuration therefore routes the three measured RawInput channels to the existing GameInput_RacingWheel analog keys, registered with Axis1D by GameInputBase. These names identify emitted keys; RawInput still reads the hardware, rather than the GameInput racing-wheel API. Keep both bundled plugins enabled. Updated the three keys in /Game/VehicleTemplate/Input/IMC_SteeringWheel to match this route. Set its existing steering Scalar modifier to (1,1,1), because RawInput already performs centering and scales the steering range. Preserved the Input Actions and all C++ functions.

The BP_VehicleAdvPlayerController already has use_steering_wheel_controls=True and references IMC_SteeringWheel; no controller changes were required.

## Verification and troubleshooting

Run Play, click inside the game viewport, and operate the wheel/pedals. Input requires the game to have focus. Use the editor command field to execute showdebug rawinput or showdebug enhancedinput. F11 enlarges the viewport; Shift+F1 releases the cursor. The latter debug view confirms IMC_SteeringWheel is active and shows its GameInput Racing Wheel mappings and resulting action values.

If input stops, verify the device remains connected with the same IDs, confirm RawInput registration in Saved/Logs/ProjectOverdrive.log, then inspect RawInput values before changing Enhanced Input or vehicle movement.

Unreal 5.8 marks RawInput deprecated. This setup uses the bundled plugin available in 5.8.3; check its availability before a future engine upgrade. Official reference: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/RawInput

## Backups

Saved/WheelDiagnostics contains pre-change copies of ProjectOverdrive.uproject, Config/DefaultInput.ini and IMC_SteeringWheel.uasset, plus the inspection/update script and logs. The Python plugin was enabled only for the commandlet invocation; it was not added as a permanent project dependency.

No .git directory was present in this workspace during the investigation, so no commit was made.


## Final validation

The user confirmed that steering, throttle and brake work in the running game after the final analog-key routing was loaded. Windows identification, RawInput registration, pedal measurements, IMC activation and asset saving were verified separately. No vehicle C++ or engine source files were edited during that initial correction.

## Manual H-pattern transmission (2026-10-04)

The clutch was physically measured on RawInput index 2, HID usage 53: 1 released and 0 fully pressed. It now emits GameInput_RacingWheel_Clutch with inversion and offset 1. IA_Clutch and IA_GearSelection were added to the existing steering wheel IMC. Gear positions 1 through 5 are GenericUSBController_Button13 through Button17. As explicitly requested by the user, the sixth lever position (measured Button18) is reverse (-1). There is no sixth forward gear or separate Button19 mapping.

BP_SportsCar_Pawn enables manual transmission, starts in neutral, and references the two new actions. SportsCar retains five forward ratios: 4.25, 2.52, 1.66, 1.22, 1.0. Automatic gear changes and reverse-as-brake are disabled in manual mode.

ManualGearShiftGate requires at least 0.8 normalized clutch input before a selector movement, including neutral and reverse. A rejected movement retains the current gear and is not queued: pressing the clutch afterwards does not engage it. Return the lever to neutral and select again while holding the clutch. This is a gear-selection interlock; it does not simulate clutch slip or engine stalls.

Validation: ProjectOverdriveEditor compiled successfully; independent asset reload verified the saved settings and all 10 mappings; Unreal automation test ProjectOverdrive.Input.ManualClutchGate passed, including late clutch presses, threshold, fifth gear, reverse, and invalid gear rejection. Physical runtime logs at 14:04 UTC verified first gear rejected at clutch=0, all six forward gears accepted at clutch=1, and below-threshold input rejected (0.518, 0.655, 0.600). The car moved during the physical test. After the requested five-speed adjustment, live hardware logs at 14:09 UTC confirmed gear=-1 accepted twice at clutch=1.000 using the sixth lever position, followed by first gear accepted. Runtime logs use MANUAL SHIFT ACCEPTED/REJECTED in Saved/Logs/ProjectOverdrive.log. Pre-change backups are in Saved/WheelDiagnostics/ManualBefore.

The user confirmed the final reverse mapping works in the running game, including R on the panel and moving backwards. Final physical validation complete.
