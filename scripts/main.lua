-- Controller Pro remap script. Saved changes reload automatically (or press F2).
--
-- on_tick(dt, input, output) runs every poll. `input` is the calibrated raw state,
-- `output` is what the virtual Xbox pad will send; change it in place.
--
-- Fields: left_x left_y right_x right_y (-1..1, up is +), l2 r2 (0..1),
--   l1 r1 l3 r3 cross circle square triangle dpad_up dpad_down dpad_left dpad_right
--   options create ps touchpad mute (true/false), gyro_x gyro_y gyro_z (deg/s, read only)
-- Helpers: clamp(v, lo, hi), lerp(a, b, t), sign(v), clock(), log("text")

function on_tick(dt, input, output)
    -- Examples (uncomment to try):

    -- Touchpad click acts as Back/View:
    -- if input.touchpad then output.create = true end

    -- Southpaw (swap sticks):
    -- output.left_x, output.right_x = output.right_x, output.left_x
    -- output.left_y, output.right_y = output.right_y, output.left_y

    -- Crouch on R3 instead of B/circle:
    -- output.circle, output.r3 = input.r3, input.circle
end
