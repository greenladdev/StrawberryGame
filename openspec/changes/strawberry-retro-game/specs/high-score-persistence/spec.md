## ADDED Requirements

### Requirement: Persistent high score
The firmware SHALL store the best score in non-volatile storage (NVS, namespace `mia`) and SHALL load it at boot. A device that has never saved a score SHALL report a high score of 0.

#### Scenario: Survives power cycle
- **WHEN** a run sets a new high score of 4200 and the device is then powered off and on
- **THEN** the title screen shows a high score of 4200

#### Scenario: Fresh device
- **WHEN** the device boots with no high score stored
- **THEN** the high score is shown as 0

### Requirement: Flash-wear-aware writes
The high score SHALL be written only when a run ends with a score higher than the stored one. It SHALL NOT be written during play.

#### Scenario: No write without a new record
- **WHEN** a run ends with a score at or below the stored high score
- **THEN** no write is made to NVS

#### Scenario: No writes during play
- **WHEN** the score passes the stored high score in the middle of a run
- **THEN** nothing is written until the run ends

### Requirement: Settings persistence
The firmware SHALL also store the mute setting and the touch calibration values in the same NVS namespace, together with a version number for the stored data. If the stored version doesn't match the firmware's, it SHALL reset only the settings whose format has changed, and SHALL keep the high score.

#### Scenario: Settings restored
- **WHEN** the device reboots after the player muted sound and calibrated the touchscreen
- **THEN** both the mute setting and the calibration are restored, and calibration does not run again

#### Scenario: Version mismatch
- **WHEN** a firmware update changes the stored calibration format
- **THEN** calibration runs again at next boot, and the high score is kept

### Requirement: Corrupt or unreadable storage
If NVS can't be opened or read, the game SHALL still start, using default values (high score 0, sound on, default calibration). It SHALL log the error and SHALL NOT crash or get stuck in a reboot loop.

#### Scenario: NVS failure
- **WHEN** the NVS partition can't be initialised
- **THEN** the game reaches the title screen with default values and logs a warning on the serial console
