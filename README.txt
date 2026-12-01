5062E — runtime step-response tuner (review build)

Install into a backup copy of D:\5062E, preserving src/ and include/ paths.
No EEZ regeneration is needed if the current chart and all axis widgets already
compile. The supplied src/ui/ui.cpp is based on your earlier uploaded version;
if you changed it locally, merge the timer call pid_ui::tick() rather than
blindly replacing your changes. Keep comp.hpp and init.cpp unchanged.

Build with your existing PROS build task, or pros make USE_PACKAGE=0.
First verify in V5Sim. The controller connection / Y / neutral-stick checks
may prevent Run if the simulator does not emulate those signals; do not remove
those checks to make the physical robot run. Have your robotics mentor review
and supervise any hardware test in an appropriately controlled test area.

What it does:
- Imports defaults from linearController and angularController at UI init.
- Each accepted run snapshots the selected edited profile and constructs a
  separate LemLib 0.5.6 PID object, with sign-flip reset and windup range.
- A driver-loop service owns test execution; the UI only publishes requests
  and reads snapshots. A 10 ms nominal update computes output and measures
  actual odometry. The UI timer renders only published samples.
- Practice only, with a connected controller, Y held and drive sticks neutral.
  Stop/release Y/joystick movement/field connection/mode change terminate or
  reject a test. Timeout, invalid pose/output and abnormal displacement are
  additional termination checks. The code limits command magnitude and slew;
  these are software constraints, not safety-rated physical speed limits.
- The target stays predrawn; samples start at actual takeover time and are
  plotted by their timestamps. Results are preserved after stopping.
- Gain edits and controller selection are blocked during queued/active runs.
  Save remains RAM only and reset restores RAM-saved values.
- The existing X-button lift macro was made nonblocking, with a tolerance,
  timeout, and manual override; it is not part of PID tuning.

Limitations:
- This is a separate bounded straight-drive / in-place-turn step controller.
  It uses the same PID implementation but not the complete LemLib moveToPoint
  or turnToHeading algorithms (e.g. lateral heading correction). It does not
  modify the autonomous chassis's stored gains. Transfer chosen gains to
  init.cpp and rebuild to use them in autonomous.
- Lift PID is not configured. No metrics or SD persistence added.
- Host mock checks passed for runtime gain edits, measured displacement,
  angle wraparound, cancellation, timeout, settling, rejection, and mode reset.
  Syntax checks used mock PROS/LVGL headers; no actual PROS build, simulator
  session, or hardware test was performed. Competition callback ordering is
  assumed to follow normal PROS lifecycle; verify on your local installation.
