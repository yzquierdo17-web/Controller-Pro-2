# Per-game profiles

Put a file here named after a game's executable and it applies while that game is the
foreground window. `eldenring.ini` (or `eldenring.exe.ini`) is used for `eldenring.exe`.

A profile only needs the keys it changes; everything else comes from `config/default.ini`.

```ini
# profiles/eldenring.ini
gyro_enabled=true
gyro_sensitivity=1.6
lightbar_r=255
lightbar_g=140
lightbar_b=0
```

While a profile is active, Save (F7) writes to that profile file. With no profile active it
writes to `config/default.ini`. The overlay shows which one is active.
